# Versioning

> **English** | [简体中文](VERSIONING_CN.md) | [Project README](../README.md)

The root [VERSION](../VERSION) file records the project version most recently merged into `main`. Development progress is recorded in [CHANGELOG.md](../CHANGELOG.md). Whether to upgrade a package version depends on that package's changes.

## Project Version

`VERSION` contains one `X.Y.Z` value and may end with a newline. Each component is a non-negative integer without leading zeros, except for zero itself. Compare components numerically from left to right. For example, `0.0.10` is higher than `0.0.9`.

| Change | When to use | Example |
| --- | --- | --- |
| Major version X | An established interface changes incompatibly | `1.3.2` → `2.0.0` |
| Minor version Y | A significant capability is added or a major stage is completed | `0.0.9` → `0.1.0` |
| Patch version Z | A fix is made or a verifiable milestone is delivered during the early `0.0.x` series | `0.0.3` → `0.0.4` |

During development, add entries under the same `## [X.Y.Z-pre] - YYYY-MM-DD` heading in both changelogs. The `-pre` suffix marks development records only. The current process publishes formal releases only. Do not include `v`, `-pre`, alpha, beta, or RC in `VERSION`. Git tags and GitHub Releases use `vX.Y.Z`.

## ROS 2 Package Versions

Each package's `package.xml` has its own `X.Y.Z` version. Explain the reason for each package version decision during review.

- Choose an initial version based on the maturity of a new package. For an existing package, evaluate a patch, minor, or major update for fixes, new behavior, or incompatible public interface changes.
- Documentation, CI, directory placeholders, and other changes that do not alter public behavior usually keep the existing version. Keep unchanged package versions when publishing the project.
- For example, when the project moves from `0.0.3` to `0.0.4`, `prodev_model` can stay at `0.0.3` if its behavior has not changed. Evaluate the control package separately when it later adds usable nodes.
- The check script compares new or modified manifests by package name against the baseline and prevents downgrades. It allows existing versions to stay unchanged. Reviewers decide whether a specific change warrants an upgrade.

## Branches and Merging

| Branch | Purpose | Project version |
| --- | --- | --- |
| `main` | Receives reviewed PRs | Updated through a release PR |
| `feature/*`, `fix/*`, `docs/*` | Feature, fix, and documentation work | Keep `VERSION` unchanged |
| `hotfix/*` | Urgent fixes that may be released immediately after merging | Keep `VERSION` unchanged |
| `release/vX.Y.Z` | Used by maintainers in this repository to prepare a formal release | Must match the branch name and exceed the baseline and existing formal tags |

All PRs targeting `main` run `Version gate`. A regular PR fails if it changes only the newline in `VERSION`. A release PR must also pass the bilingual changelog, release notes, and Docker build checks. After the release PR merges and the workflow verifies it, the workflow creates a tag and Release. See the [release guide](RELEASE.md) for details.
