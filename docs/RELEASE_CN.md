# 发布指南

> [English](RELEASE.md) | **简体中文** | [项目 README](../README.md)

以下以 `0.0.4` 为例。实际发布时根据[版本规则](VERSIONING_CN.md)选定版本。所有命令从 Git 仓库根目录执行，宿主机只需 Git 和 Docker。ROS 构建、仿真、测试和版本脚本都在容器中运行。

## 1. 配置主分支保护

维护者在工作流合入且 `Version gate` 至少运行一次后，在 GitHub 的 **Settings → Rules → Rulesets** 或分支保护设置中对 `main` 启用以下规则。

- 要求通过 PR 合并，选择 `Version gate` 为必需状态检查，要求分支在合并前与 `main` 同步。
- 禁止强制推送和删除，核对管理员绕过权限。审查对 `.github/workflows/` 和发布脚本的修改。
- 确认 Actions 可以读工作流记录，发布任务可以写标签及 Release。若标签也受保护，核对允许创建 `v*` 标签的身份。

这些设置由仓库维护者在 GitHub 上完成。工作流本身不会开启分支保护，直接推送 `main` 也不会触发发布。

## 2. 准备发布 PR

先将本次要交付的功能和修复合入 `main`。确认工作区干净，`origin` 指向上游仓库，使用完整的 Git 克隆。

```bash
git fetch origin --prune --tags
git switch -c release/v0.0.4 origin/main
```

1. 将根目录 `VERSION` 改为 `0.0.4`。按包审查 `package.xml`，保留与本次交付无关的版本。
2. 将两份日志中的 `0.0.4-pre` 节改为 `## [0.0.4] - YYYY-MM-DD`，填入相同的实际发布日期。两份日志各保留一个正式节和具体内容，检查中英文条目一致。
3. 创建 `docs/v0.0.4_release.md`，写明主要变化、使用方式、兼容性、验证结果和已知限制。该文件全文作为 GitHub Release 正文，可参考[上次发布说明](v0.0.3_release_CN.md)。

## 3. 在 Docker 中验证

普通开发分支也可执行以下版本检查。已有 `prodev_jazzy:latest` 镜像时可以直接运行第二条命令。发布前用当前 Dockerfile 重新构建镜像，需要时加上 `--build-arg MIRROR=ustc`。

```bash
docker build -t prodev_jazzy:latest .
docker run --rm --network none --user "$(id -u):$(id -g)" \
  -v "$PWD:/repo:ro" -w /repo --entrypoint bash prodev_jazzy:latest -ec '
    python3 -B -m unittest discover -s scripts -p test_check_version.py
    python3 -B scripts/check_version.py --base origin/main'
```

脚本从当前分支和工作区读取候选内容。普通 PR 来自 Fork 时，先获取上游 `main` 和标签，再将 `--base` 改为对应的 `upstream/main`。CI 使用 PR 的基线提交和来源分支。

以下命令在一次性容器的 `/qa` 中重新构建完整源码，覆盖镜像中未预装的 `prodev_control` 和 `prodev_camera`。检查七个包的安装结果，并运行 Qt 离屏测试、MID-360 无界面仿真和 D455 风格相机无界面仿真。任一测试包失败或没有执行用例都会阻止发布。

```bash
docker run --rm --network none --entrypoint /bin/bash \
  -v "$PWD:/qa/src:ro" -w /qa prodev_jazzy:latest src/scripts/test_release.sh
```

在支持图形显示的主机上执行 `bash scripts/docker_run.sh --gui`，进入容器后按[轮腿模型验收步骤](../Prodev_model/readme_CN.md#gazebo-控制与状态反馈p0-已完成)进行人工回归。将结果或未测原因写入 PR，自动测试不覆盖这些操作。

- [ ] Gazebo 正常显示，导轨模式下两个控制器均为 `active`。
- [ ] `/clock` 正常前进，`/joint_states` 有八个关节，六个腿部位置接口已被占用。
- [ ] 六秒蹲起后恢复初始姿态，左右轮 TF 随动，稳态误差小于 `0.01 rad`。
- [ ] D455 风格相机台架在无窗口模式下发布 RGB、红外、原始深度、彩色深度、CameraInfo，并提供 95 mm 红外 TF 基线。

## 4. 合并与核验

提交发布文件后推送发布分支，创建面向 `main` 的 PR。等待 `Version gate` 的版本检查、镜像构建和 Docker 测试全部通过。推荐使用合并提交或 Squash 合并，保证最终提交的第一父提交是发布前的 `main`。多提交 Rebase 合并可能使第一父提交已含新版本。

合并后查看 `Publish release`。工作流检出 PR 的实际合并提交，复核版本和第一父提交，并通过 Actions 记录核对 PR 编号、来源分支、头提交和 Docker 测试的 Git 树。核对一致才创建带注释的标签，并使用发布说明创建 GitHub Release。关闭未合并的 PR、合并普通分支或来自 Fork 的 PR 都不会发布。

```bash
git fetch origin --tags
git rev-parse 'refs/tags/v0.0.4^{commit}'
```

将输出与 PR 合并提交 SHA 比较，在 GitHub Releases 核对标签、标题和正文。下一个开发周期开始时，再为下一目标版本添加双语 `-pre` 节。

## 5. 处理失败

- PR 检查失败时，在原发布分支修复并重新测试。合并前如果 `main` 前进，先同步分支，让测试覆盖最终内容。
- 合并后遇到网络或权限问题，修复后重新运行原 `Publish release`。同名标签指向同一提交时可以补建缺失的 Release，已有 Release 保留原文。
- 找不到对应的成功测试记录、代码树不一致或标签指向其他提交时，检查 Actions 日志及 Git 历史。不要强推、删除或移动已发布标签。
- 发布后发现问题时，在 `hotfix/*` 修复或通过 PR 回退有问题的功能，保留版本历史，再走一个更高版本的发布流程。
