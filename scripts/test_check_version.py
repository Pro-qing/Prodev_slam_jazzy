from contextlib import chdir
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from check_version import check, git


def write(path, text):
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text(text, encoding='utf-8')


def package(version):
    return f'<package><name>model</name><version>{version}</version></package>'


class VersionTest(unittest.TestCase):
    def setUp(self):
        directory = self.enterContext(TemporaryDirectory())
        self.enterContext(chdir(directory))
        git('init', '-q', '-b', 'main')
        git('config', 'user.name', 'Test')
        git('config', 'user.email', 'test@example.invalid')
        write('VERSION', '0.0.9')
        write('model/package.xml', package('1.0.2'))
        self.commit()

    def commit(self):
        git('add', '.')
        git('commit', '-qm', 'fixture')

    def candidate(self):
        write('VERSION', '0.0.10\n')
        write('CHANGELOG.md', '## [0.0.10] - 2026-12-16\n\n- Model\n')
        write('CHANGELOG_CN.md', '## [0.0.10] - 2026-12-16\n\n- 模型\n')
        write('docs/v0.0.10_release.md', 'Model release')

    def test_ordinary_pr(self):
        write('CHANGELOG.md', '## [0.0.10-pre] - 2026-12-16\n')
        write('model/package.xml', package('1.1.0'))
        self.assertEqual(check('HEAD', 'feature/control', fork=True), '0.0.9')
        for changed in ['0.0.10', '0.0.9\n']:
            write('VERSION', changed)
            with self.assertRaisesRegex(ValueError, 'Only release'):
                check('HEAD', 'fix/bug')

    def test_manifest_rename_and_removal(self):
        Path('model/package.xml').unlink()
        self.assertEqual(check('HEAD', 'feature/move'), '0.0.9')
        write('nested/model/package.xml', package('1.0.1'))
        with self.assertRaisesRegex(ValueError, 'cannot decrease'):
            check('HEAD', 'feature/move')

    def test_new_manifest(self):
        for invalid in ['<bad', '<package/>', package('01.0.0'), package('1.2.3-pre')]:
            write('new/package.xml', invalid)
            with self.assertRaisesRegex(ValueError, 'new/package.xml'):
                check('HEAD', 'feature/new')

    def test_numeric_release(self):
        self.candidate()
        git('tag', 'v0.0.9')
        git('tag', 'v0.1.0-rc')
        self.assertEqual(check('HEAD', 'release/v0.0.10'), '0.0.10')
        git('tag', 'v0.0.11')
        with self.assertRaisesRegex(ValueError, 'newer'):
            check('HEAD', 'release/v0.0.10')

    def test_invalid_versions(self):
        for invalid in ['0.0.10-pre', 'v0.0.10', '0.0.010', ' 0.0.10', '0.0.10\n\n', '0.0.10\n0.0.11']:
            write('VERSION', invalid)
            with self.assertRaisesRegex(ValueError, 'expected X.Y.Z'):
                check('HEAD', 'release/v0.0.10')
        for older in ['0.0.8', '0.0.9']:
            write('VERSION', older)
            with self.assertRaisesRegex(ValueError, 'must increase'):
                check('HEAD', f'release/v{older}')

    def test_source_branch(self):
        self.candidate()
        for branch in ['release/0.0.10', 'release/v0.0.11', 'release/v0.0.10-pre']:
            with self.assertRaisesRegex(ValueError, 'Use release'):
                check('HEAD', branch)
        with self.assertRaisesRegex(ValueError, 'upstream'):
            check('HEAD', 'release/v0.0.10', fork=True)
        with self.assertRaisesRegex(ValueError, 'Only release'):
            check('HEAD', 'feature/version-management', merged=True)

    def test_changelogs(self):
        self.candidate()
        valid = Path('CHANGELOG.md').read_text()
        for invalid in ['', valid + valid, valid + '## [0.0.10-pre] - 2026-12-15',
                        valid.replace('12-16', '02-30'), valid.replace('12-16', '12-15'),
                        valid.replace('- Model', '### Added')]:
            write('CHANGELOG.md', invalid)
            with self.assertRaises(ValueError):
                check('HEAD', 'release/v0.0.10')

    def test_release_notes(self):
        self.candidate()
        notes = Path('docs/v0.0.10_release.md')
        notes.unlink()
        for text in [None, '  \n']:
            if text is not None:
                write(notes, text)
            with self.assertRaisesRegex(ValueError, 'release notes'):
                check('HEAD', 'release/v0.0.10')

    def test_retry_or_collision(self):
        self.candidate()
        self.commit()
        git('tag', '-a', 'v0.0.10', '-m', 'test')
        with self.assertRaisesRegex(ValueError, 'already exists'):
            check('HEAD^1', 'release/v0.0.10')
        self.assertEqual(check('HEAD^1', 'release/v0.0.10', merged=True), '0.0.10')
        git('tag', '-f', 'v0.0.10', 'HEAD^1')
        with self.assertRaisesRegex(ValueError, 'already exists'):
            check('HEAD^1', 'release/v0.0.10', merged=True)
