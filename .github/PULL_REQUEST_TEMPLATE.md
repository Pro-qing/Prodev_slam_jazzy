## Description

Please briefly describe what this PR does and why it is needed.

Fixes # (issue number)

## Type of Change

- [ ] Bug fix
- [ ] New feature
- [ ] Breaking change
- [ ] Documentation update
- [ ] Project release
- [ ] Other (please describe):

## Version Impact

- Project `VERSION` stays unchanged unless this is a `release/vX.Y.Z` PR.
- List affected ROS packages, their old and new versions, and why each version changed or stayed the same.
- Link the entries in both changelogs or explain why they are unnecessary.

## How Has This Been Tested?

Please describe the tests you ran and how to reproduce them.

- [ ] Built Docker image successfully
- [ ] Ran the version checks in Docker
- [ ] Tested Gazebo simulation launch
- [ ] Tested with `--gui` option
- [ ] Other:

## Checklist

- [ ] My code follows the project's code style.
- [ ] I have updated `CHANGELOG.md` and `CHANGELOG_CN.md` if applicable.
- [ ] I have tested my changes locally.
- [ ] I have added or updated documentation if needed.
- [ ] My commit messages are clear and descriptive.

## Release PRs Only

Follow the [release guide](../docs/RELEASE.md). Skip this section for regular changes.

- [ ] The upstream `release/vX.Y.Z` branch matches `VERSION` and exceeds the previous version and tags.
- [ ] Both changelogs have the same release date and no remaining `X.Y.Z-pre` heading.
- [ ] `docs/vX.Y.Z_release.md` is ready to publish.
- [ ] The full Docker workspace build, Qt tests and MID-360 tests passed.
- [ ] Recorded the Gazebo GUI, joint feedback and squat test results or explained any gaps.

## Screenshots / Logs

If applicable, add screenshots or logs to help explain your changes.
