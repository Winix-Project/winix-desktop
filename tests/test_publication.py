# SPDX-FileCopyrightText: 2026 JokanderX
# SPDX-License-Identifier: GPL-3.0-or-later
"""Publication boundaries and reviewed Desktop binary inputs, using synthetic local fixtures."""
import hashlib
import importlib.util
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from unittest import mock

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
spec = importlib.util.spec_from_file_location('publication_check', ROOT / 'tools/check-public-source.py')
checker = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checker)


class PublicationTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix='winix-desktop-public-')
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)

    def test_private_files_are_rejected_without_reading_even_when_force_added(self):
        subprocess.run(['git', 'init', '-q', str(self.root)], check=True)
        names = ['qa/private.ini', 'docs/evidence/private.txt', 'copy.log', 'release.deb', 'secret.pem']
        # Local instruction files must be rejected before reading, even when force-added.
        names += ['AGENTS.md', 'agents.md', 'docs/AgEnTs.MD', 'nested/AGENTS.override.md', 'nested/agents.OVERRIDE.MD']
        (self.root / '.gitignore').write_text('qa/\ndocs/evidence/\n*.log\n*.deb\n*.pem\n')
        for name in names:
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text('synthetic private fixture')
        subprocess.run(['git', '-C', str(self.root), 'add', '-f', '--', *names], check=True)
        original = Path.read_bytes
        def guarded_read(path):
            if str(path.relative_to(self.root)) in names:
                raise AssertionError('Private contents must not be opened')
            return original(path)
        with mock.patch.object(Path, 'read_bytes', guarded_read):
            errors = checker.check(self.root)['errors']
        for name in names:
            self.assertIn(name + ': local-only file proposed for publication', errors)

    def test_deleted_retired_index_path_does_not_enter_current_inventory(self):
        subprocess.run(['git', 'init', '-q', str(self.root)], check=True)
        path = self.root / 'old-name.txt'
        path.write_text('synthetic retired identity')
        subprocess.run(['git', '-C', str(self.root), 'add', 'old-name.txt'], check=True)
        path.unlink()
        self.assertNotIn('old-name.txt', checker.inventory(self.root))
        self.assertEqual(checker.check(self.root)['errors'], [])

    def test_source_installer_is_public_and_build_directories_are_private(self):
        (self.root / 'tools').mkdir()
        (self.root / 'tools/install-local.py').write_text('print(\"synthetic\")\n')
        self.assertFalse(checker.private('tools/install-local.py'))
        self.assertTrue(checker.private('install-local/profile.txt'))
        self.assertTrue(checker.private('build/cache.txt'))
        self.assertEqual(checker.check(self.root)['errors'], [])

    def test_relative_links_work_and_private_or_missing_targets_fail(self):
        (self.root / 'guide.md').write_text('# Guide\nSynthetic public guide.\n')
        readme = self.root / 'README.md'
        readme.write_text('[guide](guide.md#guide)')
        self.assertEqual(checker.check(self.root)['errors'], [])
        readme.write_text('[private](qa/log.txt) [absent](guide.md#absent)')
        errors = checker.check(self.root)['errors']
        self.assertTrue(any('local/private link' in e for e in errors))
        self.assertTrue(any('unavailable Markdown heading' in e for e in errors))

    def test_symlinks_are_rejected(self):
        (self.root / 'link.txt').symlink_to('/synthetic/unavailable')
        self.assertTrue(any('must not follow symlinks' in e for e in checker.check(self.root)['errors']))

    def test_secret_values_are_withheld(self):
        token = 'ghp_' + 'A' * 36
        (self.root / 'config.txt').write_text(token)
        errors = checker.check(self.root)['errors']
        self.assertTrue(any('possible GitHub token' in e for e in errors))
        self.assertNotIn(token, json.dumps(errors))

    def test_personal_paths_are_rejected_but_examples_are_allowed(self):
        path = self.root / 'guide.txt'
        path.write_text('/home/example/Documents/file.txt')
        self.assertEqual(checker.check(self.root)['errors'], [])
        path.write_text('/home/' + 'private-account' + '/Documents/file.txt')
        self.assertTrue(any('workstation-specific' in e for e in checker.check(self.root)['errors']))

    def test_pinned_template_is_accepted_but_changed_bytes_are_rejected(self):
        name, expected = next(iter(checker.TEMPLATES.items()))
        path = self.root / name
        path.parent.mkdir(parents=True)
        shutil.copyfile(ROOT / name, path)
        self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), expected)
        self.assertEqual(checker.check(self.root)['errors'], [])
        path.write_bytes(path.read_bytes() + b'changed')
        self.assertTrue(any('checksum' in e for e in checker.check(self.root)['errors']))

    def test_unreviewed_media_and_active_svg_are_rejected(self):
        (self.root / 'photo.jpg').write_bytes(b'synthetic image')
        (self.root / 'icon.svg').write_text('<svg xmlns="http://www.w3.org/2000/svg"><script>synthetic</script></svg>')
        errors = checker.check(self.root)['errors']
        self.assertTrue(any('unapproved media' in e for e in errors))
        self.assertTrue(any('active or embedded SVG' in e or 'active or embedded' in e for e in errors))

    def test_screenshot_digest_and_metadata_are_both_required(self):
        def chunk(kind, payload):
            return struct.pack('>I', len(payload)) + kind + payload + struct.pack('>I', zlib.crc32(kind + payload))
        clean = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 1, 1, 8, 2, 0, 0, 0))
        end = chunk(b'IDAT', zlib.compress(b'\0\0\0\0')) + chunk(b'IEND', b'')
        path = self.root / 'docs/images/screenshots/example.png'
        path.parent.mkdir(parents=True)
        path.write_bytes(clean + end)
        approval = self.root / 'tools/approved-artwork.json'
        approval.parent.mkdir()
        self.assertTrue(any('privacy-review digest' in e for e in checker.check(self.root)['errors']))
        approval.write_text(json.dumps({'readme_screenshots': {'docs/images/screenshots/example.png': hashlib.sha256(path.read_bytes()).hexdigest()}}))
        self.assertEqual(checker.check(self.root)['errors'], [])
        path.write_bytes(clean + chunk(b'tEXt', b'Comment\0private synthetic text') + end)
        approval.write_text(json.dumps({'readme_screenshots': {'docs/images/screenshots/example.png': hashlib.sha256(path.read_bytes()).hexdigest()}}))
        self.assertTrue(any('unreviewed PNG metadata' in e for e in checker.check(self.root)['errors']))

    def test_environment_example_is_scanned_as_public_source(self):
        (self.root / '.env.example').write_text('SYNTHETIC_OPTION=example\n')
        self.assertEqual(checker.check(self.root)['errors'], [])

    def test_only_the_three_approved_template_locations_are_accepted(self):
        for name in checker.TEMPLATES:
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / name, path)
        self.assertEqual(checker.check(self.root)['errors'], [])
        (self.root / 'personal.docx').write_bytes((ROOT / next(iter(checker.TEMPLATES))).read_bytes())
        self.assertTrue(any('personal.docx: unapproved media' in e for e in checker.check(self.root)['errors']))

    def test_reviewed_jpeg_rejects_added_exif_and_comments(self):
        clean = (ROOT / 'docs/images/screenshots/winix-desktop-overview.jpg').read_bytes()
        self.assertEqual(checker.jpeg_metadata_errors(clean), [])
        for marker, payload in ((0xe1, b'Exif\0\0synthetic'), (0xfe, b'private synthetic comment')):
            segment = b'\xff' + bytes([marker]) + struct.pack('>H', len(payload) + 2) + payload
            self.assertIn('unreviewed JPEG metadata', checker.jpeg_metadata_errors(clean[:2] + segment + clean[2:]))
        self.assertTrue(checker.jpeg_metadata_errors(clean[:-2]))

    def test_exporter_checks_only_an_isolated_synthetic_project(self):
        project = self.root / 'project'
        (project / 'tools').mkdir(parents=True)
        for name in ('check-public-source.py', 'public_source.py', 'prepare-public-source.py'):
            shutil.copyfile(ROOT / 'tools' / name, project / 'tools' / name)
        (project / 'README.md').write_text('# Synthetic project\n')
        output = self.root / 'prepared'
        result = subprocess.run([sys.executable, '-B', str(project / 'tools/prepare-public-source.py'), '--output', str(output)], capture_output=True, text=True, check=True)
        report = json.loads(result.stdout)
        self.assertFalse(report['published'])
        self.assertEqual((output / 'README.md').read_text(), '# Synthetic project\n')
        self.assertEqual(checker.check(output)['errors'], [])
        again = subprocess.run([sys.executable, '-B', str(project / 'tools/prepare-public-source.py'), '--output', str(output)], capture_output=True, text=True)
        self.assertNotEqual(again.returncode, 0)

    def test_embedded_artwork_requires_the_exact_reviewed_asset(self):
        name = next(iter(checker.EMBEDDED_ARTWORK))
        path = self.root / name
        path.parent.mkdir(parents=True)
        shutil.copyfile(ROOT / name, path)
        self.assertEqual(checker.check(self.root)['errors'], [])
        (self.root / 'unknown.svg').write_bytes(path.read_bytes())
        self.assertTrue(any('unknown.svg: unreviewed active or embedded' in e for e in checker.check(self.root)['errors']))
        path.write_bytes(path.read_bytes() + b'<!-- changed -->')
        self.assertTrue(any('artwork checksum mismatch' in e for e in checker.check(self.root)['errors']))
