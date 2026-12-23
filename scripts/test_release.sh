#!/usr/bin/env bash
set -eo pipefail

source /opt/ros/jazzy/setup.bash
colcon build --parallel-workers 3
source install/setup.bash

for package in Prodev_bringup Prodev_slam prodev_control prodev_control_ui prodev_model prodev_sensor prodev_camera; do
    test -f "install/$package/share/$package/package.xml" || {
        echo "Missing installed package $package" >&2
        exit 1
    }
done

colcon test --packages-select prodev_control_ui prodev_sensor prodev_camera --return-code-on-test-failure || {
    colcon test-result --verbose
    exit 1
}
for package in prodev_control_ui prodev_sensor prodev_camera; do
    colcon test-result --test-result-base "build/$package" --verbose
    python3 - "$package" <<'PY'
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

package = sys.argv[1]
results = Path('build', package, 'test_results', package)
if not any(case.find('skipped') is None and case.get('status') != 'notrun'
           for report in results.glob('*.xml')
           for case in ET.parse(report).iter('testcase')):
    sys.exit(f'No tests executed for {package}')
PY
done
