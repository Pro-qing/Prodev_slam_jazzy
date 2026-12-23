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
- [ ] Tested the standalone D455-style camera stand in headless mode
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
- [ ] The full Docker workspace build, Qt tests, MID-360 tests and D455-style camera tests passed.
- [ ] Recorded the Gazebo GUI, joint feedback and squat test results or explained any gaps.

## Screenshots / Logs

If applicable, add screenshots or logs to help explain your changes.

---

## PR 描述

请简要说明此 PR 的改动及其必要性。

修复问题编号：#（issue 编号）

## 改动类型

- [ ] 问题修复
- [ ] 新功能
- [ ] 不兼容的变更
- [ ] 文档更新
- [ ] 项目发布
- [ ] 其他（请说明）：

## 版本影响

- 除非此 PR 属于 `release/vX.Y.Z`，否则保持项目 `VERSION` 不变。
- 列出受影响的 ROS 功能包、原版本与新版本，并说明每个版本变更或保持不变的原因。
- 链接到双语更新日志中的条目，或说明为何无需更新。

## 如何测试

请说明运行过的测试以及复现方法。

- [ ] Docker 镜像构建成功
- [ ] 已在 Docker 中运行版本检查
- [ ] 已测试 Gazebo 仿真启动
- [ ] 已在无窗口模式下测试 D455 风格独立相机台架
- [ ] 已测试 `--gui` 选项
- [ ] 其他：

## 检查清单

- [ ] 我的代码符合项目代码风格。
- [ ] 适用时，我已更新 `CHANGELOG.md` 和 `CHANGELOG_CN.md`。
- [ ] 我已在本地测试改动。
- [ ] 需要时，我已添加或更新文档。
- [ ] 我的提交信息简洁且有说明性。

## 仅适用于发布 PR

遵循[发布指南](../docs/RELEASE_CN.md)。普通 PR 可跳过本节。

- [ ] 上游 `release/vX.Y.Z` 分支与 `VERSION` 匹配，且高于此前版本和标签。
- [ ] 两份更新日志使用相同发布日期，且没有遗留 `X.Y.Z-pre` 标题。
- [ ] `docs/vX.Y.Z_release.md` 已准备好发布。
- [ ] 完整 Docker 工作区构建、Qt 测试、MID-360 测试和 D455 风格相机测试均已通过。
- [ ] 已记录 Gazebo GUI、关节反馈和下蹲测试结果，或说明未完成的项目。

## 截图 / 日志

如适用，请添加截图或日志，帮助说明改动。
