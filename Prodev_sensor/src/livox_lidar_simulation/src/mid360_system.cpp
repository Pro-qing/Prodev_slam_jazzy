// SPDX-License-Identifier: GPL-3.0-only
#include <ament_index_cpp/get_package_share_directory.hpp>
#include <gz/common/Console.hh>
#include <gz/math/Pose3.hh>
#include <gz/math/Vector3.hh>
#include <gz/msgs/PointCloudPackedUtils.hh>
#include <gz/msgs/convert/StdTypes.hh>
#include <gz/plugin/Register.hh>
#include <gz/sim/EntityComponentManager.hh>
#include <gz/sim/System.hh>
#include <gz/sim/Util.hh>
#include <gz/sim/components/CustomSensor.hh>
#include <gz/sim/components/Link.hh>
#include <gz/sim/components/Pose.hh>
#include <gz/sim/components/RaycastData.hh>
#include <gz/transport/Node.hh>

#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace prodev_sensor
{
namespace
{
constexpr std::size_t kDirectionsPerFrame = 20'000;
constexpr std::size_t kDirectionsPerCycle = 800'000;
constexpr auto kFramePeriod = std::chrono::milliseconds(100);
constexpr double kMinRange = 0.1;
using Directions = std::vector<gz::math::Vector3d>;
using Duration = std::chrono::steady_clock::duration;
using NeedsRaycast = gz::sim::components::NeedsRaycast;
using RaycastData = gz::sim::components::RaycastData;
using WorldPose = gz::sim::components::WorldPose;

template<typename T>
bool readNumber(std::string_view &row, T &value, bool last = false)
{
  const char *end = row.data() + row.size();
  const auto [ptr, error] = std::from_chars(row.data(), end, value);
  if (error != std::errc{})
    return false;
  if (last)
    return ptr == end;
  if (ptr == end || *ptr != ',')
    return false;
  row.remove_prefix(ptr + 1 - row.data());
  return true;
}

Directions loadDirections()
{
  const auto path = ament_index_cpp::get_package_share_directory("prodev_sensor") +
      "/scan_mode/mid360.csv";
  std::ifstream input(path);
  std::string line;
  if (!std::getline(input, line) ||
      line.substr(0, line.find('\r')) != "Time/s,Azimuth/deg,Zenith/deg")
    throw std::runtime_error("Missing or invalid MID-360 scan table: " + path);

  Directions directions;
  directions.reserve(kDirectionsPerCycle);
  const double radians = std::acos(-1.0) / 180.0;
  while (std::getline(input, line))
  {
    std::string_view row(line);
    if (!row.empty() && row.back() == '\r')
      row.remove_suffix(1);
    std::size_t index;
    double azimuth, zenith;
    if (!readNumber(row, index) || index != directions.size() + 1 ||
        !readNumber(row, azimuth) || !readNumber(row, zenith, true) ||
        !std::isfinite(azimuth) || !(zenith >= 0.0 && zenith <= 180.0))
      throw std::runtime_error("Invalid MID-360 firing at row " +
                               std::to_string(directions.size() + 2) + " in " + path);
    const double elevation = (90.0 - zenith) * radians;
    const double horizontal = std::cos(elevation);
    directions.emplace_back(horizontal * std::cos(azimuth * radians),
                            horizontal * std::sin(azimuth * radians), std::sin(elevation));
  }
  if (input.bad() || directions.size() != kDirectionsPerCycle)
    throw std::runtime_error("Expected 800000 MID-360 firings in " + path);
  return directions;
}
}  // namespace

class Mid360System final : public gz::sim::System, public gz::sim::ISystemConfigure,
    public gz::sim::ISystemPreUpdate, public gz::sim::ISystemPostUpdate,
    public gz::sim::ISystemReset
{
public:
  void Configure(const gz::sim::Entity &entity, const std::shared_ptr<const sdf::Element> &sdf,
                 gz::sim::EntityComponentManager &ecm, gz::sim::EventManager &) override
  {
    const auto *sensor = ecm.Component<gz::sim::components::CustomSensor>(entity);
    maxRange = sdf->Get<double>("max_range", 40.0).first;
    if (!sensor || !std::isfinite(maxRange) || maxRange <= kMinRange)
    {
      gzerr << "MID-360 needs a custom sensor and a finite max_range above 0.1 m.\n";
      return;
    }
    try
    {
      // All instances share the immutable trajectory and keep their own scan cursor.
      static const Directions table = loadDirections();
      directions = &table;
    }
    catch (const std::exception &error)
    {
      gzerr << error.what() << '\n';
      return;
    }
    const auto &description = sensor->Data();
    const auto frame = sdf->Get<std::string>("frame_id", description.Name() + "_link").first;
    publisher = node.Advertise<gz::msgs::PointCloudPacked>(description.Topic());
    if (!publisher)
    {
      gzerr << "Invalid MID-360 point cloud topic: " << description.Topic() << '\n';
      return;
    }
    sensorEntity = entity;
    // RaycastData must belong to a physical Link. Custom sensor entities are
    // not part of the physics scene, even though they can publish data.
    raycastEntity = entity;
    while (raycastEntity != gz::sim::kNullEntity &&
           !ecm.Component<gz::sim::components::Link>(raycastEntity))
      raycastEntity = ecm.ParentEntity(raycastEntity);
    if (raycastEntity == gz::sim::kNullEntity)
    {
      gzerr << "MID-360 could not find a physical link ancestor for the sensor.\n";
      return;
    }
    gz::msgs::InitPointCloudPacked(cloud, frame, false,
        {{"xyz", gz::msgs::PointCloudPacked::Field::FLOAT32},
         {"intensity", gz::msgs::PointCloudPacked::Field::FLOAT32}});
    cloud.set_height(1);
    cloud.set_width(kDirectionsPerFrame);
    cloud.set_row_step(cloud.width() * cloud.point_step());
    const std::uint16_t endianProbe = 1;
    cloud.set_is_bigendian(*reinterpret_cast<const unsigned char *>(&endianProbe) == 0);
    cloud.set_is_dense(false);
    cloud.mutable_data()->resize(cloud.row_step());
  }

  void Reset(const gz::sim::UpdateInfo &, gz::sim::EntityComponentManager &) override
  {
    rewind();
  }

  void PreUpdate(const gz::sim::UpdateInfo &info, gz::sim::EntityComponentManager &ecm) override
  {
    if (raycastEntity == gz::sim::kNullEntity)
      return;
    if (info.simTime < lastTime)
      rewind();
    lastTime = info.simTime;
    pending = false;
    const auto linkPose = gz::sim::worldPose(raycastEntity, ecm);
    const auto sensorPose = gz::sim::worldPose(sensorEntity, ecm);
    const auto sensorToLink = linkPose.Inverse() * sensorPose;
    auto *worldPose = ecm.Component<WorldPose>(raycastEntity);
    if (!worldPose)
      worldPose = ecm.CreateComponent(raycastEntity, WorldPose(linkPose));
    else
      worldPose->Data() = linkPose;
    if (!worldPose)
      return;
    auto *component = ecm.Component<RaycastData>(raycastEntity);
    auto *needsRaycast = ecm.Component<NeedsRaycast>(raycastEntity);
    // Clear the previous request and ray batch before preparing the next frame.
    if (component)
      component->Data().rays.clear();
    if (needsRaycast)
      needsRaycast->Data() = false;
    if (info.paused)
      return;
    if (!nextScan)
      nextScan = info.simTime - info.dt + kFramePeriod;
    if (info.simTime < *nextScan)
      return;
    *nextScan += kFramePeriod;
    if (!component)
      component = ecm.CreateComponent(raycastEntity, RaycastData());
    if (!component)
      return;
    if (!needsRaycast)
      needsRaycast = ecm.CreateComponent(raycastEntity, NeedsRaycast(false));
    if (!needsRaycast)
      return;
    pendingCursor = cursor;
    auto &rays = component->Data().rays;
    rays.reserve(kDirectionsPerFrame);
    for (std::size_t i = 0; i < kDirectionsPerFrame; ++i)
    {
      const auto &direction = (*directions)[pendingCursor + i];
      const auto start = sensorToLink.Pos();
      const auto end = start + sensorToLink.Rot().RotateVector(direction * maxRange);
      rays.push_back({start, end});
    }
    // Request this batch during the current physics update.
    needsRaycast->Data() = true;
    pending = true;
  }

  void PostUpdate(const gz::sim::UpdateInfo &info,
                  const gz::sim::EntityComponentManager &ecm) override
  {
    if (!pending)
      return;
    const auto *component = ecm.Component<RaycastData>(raycastEntity);
    if (!component || component->Data().results.size() != kDirectionsPerFrame)
    {
      if (!reportedMissingResults)
      {
        const auto *request = ecm.Component<NeedsRaycast>(raycastEntity);
        const auto *worldPose = ecm.Component<WorldPose>(raycastEntity);
        const auto rayCount = component ? component->Data().rays.size() : 0;
        const auto resultCount = component ? component->Data().results.size() : 0;
        gzerr << "MID-360 raycast batch incomplete (rays=" << rayCount
              << ", results=" << resultCount << ", NeedsRaycast="
              << (request && request->Data()) << ", WorldPose=" << (worldPose != nullptr)
              << "). Check the physics backend and sensor pose.\n";
      }
      reportedMissingResults = true;
      return;
    }
    reportedMissingResults = false;
    const auto &results = component->Data().results;
    char *data = cloud.mutable_data()->data();
    for (std::size_t i = 0; i < results.size(); ++i)
    {
      // A hit in the blind zone still occludes anything behind it.
      const double hitRange = results[i].fraction * maxRange;
      const bool hit = hitRange >= kMinRange && hitRange <= maxRange;
      const double range = hit ? hitRange : std::numeric_limits<double>::quiet_NaN();
      // Physics backends may report a hit point with a small numerical or
      // broad-phase projection error. The fraction is defined along the
      // requested ray, so reconstruct the return from the scan direction.
      const auto point = hit ?
          (*directions)[pendingCursor + i] * range :
          gz::math::Vector3d{std::numeric_limits<double>::quiet_NaN(),
                             std::numeric_limits<double>::quiet_NaN(),
                             std::numeric_limits<double>::quiet_NaN()};
      // The Harmonic raycast component does not expose collision retro values.
      // Publish a deterministic hit flag so RViz can distinguish returns from NaNs.
      const float pointData[] = {
        static_cast<float>(point.X()), static_cast<float>(point.Y()),
        static_cast<float>(point.Z()), hit ? 1.0F : 0.0F};
      std::memcpy(data + i * cloud.point_step(), pointData, sizeof(pointData));
    }
    gz::msgs::Set(cloud.mutable_header()->mutable_stamp(), info.simTime);
    publisher.Publish(cloud);
    cursor = (pendingCursor + kDirectionsPerFrame) % directions->size();
  }

private:
  void rewind()
  {
    cursor = 0;
    pending = false;
    nextScan.reset();
    lastTime = Duration::zero();
  }

  gz::sim::Entity sensorEntity{gz::sim::kNullEntity};
  gz::sim::Entity raycastEntity{gz::sim::kNullEntity};
  gz::transport::Node node;
  gz::transport::Node::Publisher publisher;
  gz::msgs::PointCloudPacked cloud;
  const Directions *directions{nullptr};
  std::size_t cursor{0};
  std::size_t pendingCursor{0};
  double maxRange{40.0};
  Duration lastTime{};
  std::optional<Duration> nextScan;
  bool pending{false};
  bool reportedMissingResults{false};
};
}  // namespace prodev_sensor

GZ_ADD_PLUGIN(prodev_sensor::Mid360System, gz::sim::System, gz::sim::ISystemConfigure,
              gz::sim::ISystemPreUpdate, gz::sim::ISystemPostUpdate, gz::sim::ISystemReset)
