# D455 CAD resource

`meshes/d455_external.stl` is a converted D455 external housing mesh sourced from the public IntelRealSense ROS description repository.

- Source mesh: `https://raw.githubusercontent.com/IntelRealSense/realsense-ros/development/realsense2_description/meshes/d455.stl`
- Source project: `https://github.com/IntelRealSense/realsense-ros`
- Source license: Apache License 2.0
- Source units: millimetres
- Installed mesh units: metres

The source mesh is first converted into the installed mesh-local frame as follows

- source Y becomes mesh-local +X
- source X becomes mesh-local +Y
- source Z becomes mesh-local +Z after centering the 26 mm height around the link origin

The housing visual in `urdf/d455.xacro` then applies `rpy="0 1.57079632679 0"`, a +90° rotation about +Y. This maps mesh-local +Z, the CAD front direction, to `d455_link` +X. The rotation is applied only to the CAD visual and does not affect camera sensors, optical frames, or the depth baseline.

The mesh is used for visual appearance. The URDF collision remains a simple envelope so Gazebo collision checks stay inexpensive. The three dark front apertures in the URDF mark the RGB and infrared optical locations. The depth stream uses the left infrared optical origin, matching the simulated depth sensor definition.
