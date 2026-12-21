# Contributing to Prodev SLAM Jazzy

> **English** | [简体中文](CONTRIBUTING_CN.md) | [Project README](README.md)

Thank you for your interest in contributing to this project!

## How to Contribute

1. Fork the repository and clone it to your local machine.
2. Create a new branch for your feature or bug fix:
   ```bash
   git checkout -b feature/your-feature-name
   ```
3. Make your changes and test them locally using Docker:
   ```bash
   bash scripts/docker_run.sh --build --gui
   ```
4. Ensure your code follows the existing style and conventions.
5. Update `CHANGELOG.md` and `CHANGELOG_CN.md` if your change is user-facing.
6. Commit your changes with clear and descriptive messages.
7. Push to your fork and open a Pull Request against the `main` branch.

## Development Workflow

- Use `feature/*` branches for new features.
- Use `fix/*` branches for bug fixes.
- Use `docs/*` for documentation and `hotfix/*` for urgent fixes.
- Keep commits focused and atomic.
- Write commit messages in English or Chinese, but be concise and descriptive.

## Versions and Releases

Keep the root `VERSION` unchanged in regular PRs. Record user-facing changes in both `X.Y.Z-pre` sections. Review each ROS package version independently and explain any `package.xml` version decisions in the PR. See [versioning](docs/VERSIONING.md).

Run scripts, builds, tests and simulations in Docker. The [release guide](docs/RELEASE.md) includes local commands. All PRs into `main` run `Version gate`. Only an upstream `release/vX.Y.Z` PR may advance `VERSION`. It also requires matching changelogs, release notes and Docker tests. Publishing runs after merge.

## Code Style

- Python: follow PEP 8.
- C++: follow the ROS 2 style guide.
- Launch files: keep parameters explicit and add comments for non-trivial logic.

## Reporting Issues

If you find a bug or have a feature request, please open an issue using the provided templates.

## License

By contributing, you agree that your contributions will be licensed under the same license as the project.
