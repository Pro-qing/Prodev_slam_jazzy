import argparse
from datetime import date
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET


VERSION = re.compile(r'(?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2}')


def git(*args):
    return subprocess.check_output(['git', *args]).decode('utf-8')


def numbers(value, source):
    if not VERSION.fullmatch(value):
        raise ValueError(f'{source}: expected X.Y.Z without leading zeros, got {value!r}')
    return tuple(map(int, value.split('.')))


def manifest(text, path):
    try:
        root = ET.fromstring(text)
    except ET.ParseError as error:
        raise ValueError(f'{path}: {error}') from error
    name = root.findtext('name', '').strip()
    if root.tag != 'package' or not name or len(root.findall('version')) != 1:
        raise ValueError(f'{path}: expected a package name and one version')
    return name, numbers(root.findtext('version'), path)


def check_packages(base):
    files = git('ls-tree', '-r', '-z', '--name-only', base).split('\0')
    previous = {}
    versions = {}
    for path in files:
        if Path(path).name == 'package.xml':
            previous[path] = git('show', f'{base}:{path}')
            name, version = manifest(previous[path], path)
            versions[name] = version

    files = git('ls-files', '-z', '--cached', '--others', '--exclude-standard').split('\0')
    for path in files:
        if Path(path).name != 'package.xml' or not Path(path).is_file():
            continue
        text = Path(path).read_text(encoding='utf-8')
        if text == previous.get(path):
            continue
        name, version = manifest(text, path)
        if name in versions and version < versions[name]:
            raise ValueError(f'{path}: version of {name} cannot decrease')


def changelog_date(path, version):
    text = Path(path).read_text(encoding='utf-8')
    heading = rf'^##\s+\[{re.escape(version)}'
    if re.search(heading + r'-pre\]', text, re.MULTILINE):
        raise ValueError(f'{path}: remove the [{version}-pre] heading')
    sections = re.split(r'^##[ \t]+', text, flags=re.MULTILINE)[1:]
    matches = [section for section in sections if section.startswith(f'[{version}]')]
    if len(matches) != 1:
        raise ValueError(f'{path}: expected one ## [{version}] - YYYY-MM-DD section')
    title, _, body = matches[0].partition('\n')
    match = re.fullmatch(rf'\[{re.escape(version)}\] - ([0-9]{{4}}-[0-9]{{2}}-[0-9]{{2}})', title)
    if not match or not any(line.strip() and not line.startswith('#') for line in body.splitlines()):
        raise ValueError(f'{path}: invalid heading or empty section for {version}')
    try:
        return date.fromisoformat(match[1])
    except ValueError as error:
        raise ValueError(f'{path}: invalid release date {match[1]}') from error


def check_release(version, current, merged):
    tag = f'v{version}'
    tags = git('tag', '--list', 'v*').splitlines()
    if tag in tags:
        if not merged or git('rev-parse', f'refs/tags/{tag}^{{commit}}') != git('rev-parse', 'HEAD'):
            raise ValueError(f'{tag} already exists. Never move a published tag.')
    else:
        for existing in tags:
            if VERSION.fullmatch(existing[1:]) and numbers(existing[1:], existing) > current:
                raise ValueError(f'{tag} must be newer than {existing}')

    if changelog_date('CHANGELOG.md', version) != changelog_date('CHANGELOG_CN.md', version):
        raise ValueError('Release dates must match in both changelogs')
    notes = Path(f'docs/{tag}_release.md')
    if not notes.is_file() or not notes.read_text(encoding='utf-8').strip():
        raise ValueError(f'Add release notes to {notes}')


def check(base, branch, fork=False, merged=False):
    before = git('show', f'{base}:VERSION')
    after = Path('VERSION').read_bytes().decode('utf-8')
    version = after.removesuffix('\n')
    current = numbers(version, 'VERSION')
    release = branch.startswith('release/')
    if release:
        if fork or branch != f'release/v{version}':
            raise ValueError(f'Use release/v{version} in the upstream repository')
        if current <= numbers(before.removesuffix('\n'), f'{base}:VERSION'):
            raise ValueError(f'VERSION must increase from {before.strip()}')
        check_release(version, current, merged)
    elif merged or before != after:
        raise ValueError('Only release/vX.Y.Z branches may change VERSION or publish')
    check_packages(base)
    return version


def main():
    parser = argparse.ArgumentParser(description='Check project and ROS package versions from the repository root.')
    parser.add_argument('--base', default='origin/main')
    parser.add_argument('--branch', help='PR source branch, defaults to the local branch')
    parser.add_argument('--fork', action='store_true')
    parser.add_argument('--merged', action='store_true', help='Check a merged release against its first parent')
    args = parser.parse_args()
    branch = args.branch or git('branch', '--show-current').strip()
    if not branch:
        parser.error('Pass --branch when HEAD is detached')
    base = 'HEAD^1' if args.merged else args.base
    print(check(base, branch, args.fork, args.merged))


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(f'Version check failed: {error}')
