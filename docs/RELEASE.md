# Release Guide

> **English** | [简体中文](RELEASE_CN.md) | [Project README](../README.md)

This guide uses version `0.0.4` as an example. Choose the actual version according to the [versioning rules](VERSIONING.md). Run all commands from the Git repository root. The host only needs Git and Docker. Run ROS builds, simulation, tests, and version scripts inside the container.

## 1. Configure Main Branch Protection

After the workflow has been merged and `Version gate` has run at least once, maintainers should enable the following rules for `main` under GitHub **Settings → Rules → Rulesets** or the branch protection settings.

- Require pull requests and select `Version gate` as a required status check. Require the branch to be up to date before merging.
- Prohibit force pushes and deletion, and review administrator bypass permissions. Review changes to `.github/workflows/` and release scripts.
- Confirm that Actions can read workflow records and the release job can write tags and Releases. If tags are also protected, confirm which identities can create `v*` tags.

Repository maintainers configure these settings in GitHub. The workflow does not enable branch protection, and pushing directly to `main` does not trigger a release.

## 2. Prepare a Release PR

First merge the features and fixes for this delivery into `main`. Confirm that the working tree is clean, `origin` points to the upstream repository, and the repository is a full Git clone.

```bash
git fetch origin --prune --tags
git switch -c release/v0.0.4 origin/main
```

1. Set the root `VERSION` file to `0.0.4`. Review each `package.xml` and keep versions unchanged for packages unrelated to this release.
2. Change the `0.0.4-pre` section in both changelogs to `## [0.0.4] - YYYY-MM-DD`, using the same actual release date. Keep one formal section with concrete entries in each changelog, and check that the English and Chinese entries match.
3. Create `docs/v0.0.4_release.md` with the main changes, usage, compatibility, validation results, and known limitations. This file becomes the full GitHub Release description. See the [previous release notes](v0.0.3_release.md) for reference.

## 3. Verify in Docker

You can run these version checks on a regular development branch. If the `prodev_jazzy:latest` image already exists, you can run the second command directly. Before a release, rebuild the image from the current Dockerfile. Add `--build-arg MIRROR=ustc` if needed.

```bash
docker build -t prodev_jazzy:latest .
docker run --rm --network none --user "$(id -u):$(id -g)" \
  -v "$PWD:/repo:ro" -w /repo --entrypoint bash prodev_jazzy:latest -ec '
    python3 -B -m unittest discover -s scripts -p test_check_version.py
    python3 -B scripts/check_version.py --base origin/main'
```

The script reads the candidate content from the current branch and working tree. For a regular PR from a fork, fetch upstream `main` and the tags first, then change `--base` to the corresponding `upstream/main`. CI uses the PR base commit and source branch.

The following command rebuilds the complete source tree in a disposable container under `/qa`, including `prodev_control` and `prodev_camera`, which are not preinstalled in the image. It checks the installation of seven packages and runs the Qt offscreen tests, the headless MID-360 simulation, and the headless D455-style camera simulation. A failing test package or a package with no executed tests blocks the release.

```bash
docker run --rm --network none --entrypoint /bin/bash \
  -v "$PWD:/qa/src:ro" -w /qa prodev_jazzy:latest src/scripts/test_release.sh
```

On a host with graphics support, run `bash scripts/docker_run.sh --gui`. Then follow the [wheel-leg model acceptance steps](../Prodev_model/readme.md#gazebo-control-and-state-feedback-p0-complete) for manual regression. Record the results or explain why a check was not run in the PR. Automated tests do not cover these operations.

- [ ] Gazebo renders correctly, and both controllers are `active` in test-rail mode.
- [ ] `/clock` advances, `/joint_states` contains eight joints, and all six leg position interfaces are claimed.
- [ ] After a six-second squat, the robot returns to its initial pose, both wheel TFs move with the wheels, and the steady-state error is below `0.01 rad`.
- [ ] The D455-style camera stand publishes RGB, infrared, raw depth, colorized depth, CameraInfo, and the 95 mm infrared TF baseline in headless mode.

## 4. Merge and Verify

Push the release branch after committing the release files, then create a PR targeting `main`. Wait for the `Version gate` version check, image build, and Docker tests to pass. A merge commit or Squash merge is recommended so the final commit's first parent is the pre-release `main`. A multi-commit Rebase merge may make the first parent already contain the new version.

After merging, inspect `Publish release`. The workflow checks out the actual PR merge commit, verifies the version and first parent, and compares the PR number, source branch, head commit, and Docker test Git tree against the Actions records. It creates an annotated tag and GitHub Release from the release notes only when these records match. Closing an unmerged PR, merging a regular branch, or merging a PR from a fork does not publish a release.

```bash
git fetch origin --tags
git rev-parse 'refs/tags/v0.0.4^{commit}'
```

Compare the output with the PR merge commit SHA, then check the tag, title, and body on GitHub Releases. At the start of the next development cycle, add a `-pre` section for the next target version.

## 5. Troubleshooting

- If a PR check fails, fix the issue on the existing release branch and test again. If `main` advances before merging, sync the branch so the final content is tested.
- If a network or permissions problem occurs after merging, fix it and rerun the original `Publish release` workflow. If a tag with the same name points to the same commit, the missing Release can be created. Keep an existing Release body unchanged.
- If the matching successful test record cannot be found, the Git tree differs, or the tag points to another commit, inspect the Actions logs and Git history. Do not force-push, delete, or move a published tag.
- If a problem is found after release, fix it on `hotfix/*` or revert the affected feature in a PR. Keep the version history and follow the release process with a higher version.
