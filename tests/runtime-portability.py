#!/usr/bin/python3
"""Probe real plugins in alternate layouts and verify failure leaves settings intact."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from bundle_fixture import copy_bundle

ROOT = Path(__file__).resolve().parents[1]
PLUGIN = Path(sys.argv.pop(1)).resolve()
HELPER = Path(os.environ["WINIX_DESKTOP_RUNTIME"])
CLI = ROOT / "tools/winix-desktop"


class Portability(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="winixdesktop-portability-")
        self.addCleanup(self.temp.cleanup)
        self.home = Path(self.temp.name)
        self.env = dict(os.environ, HOME=str(self.home), XDG_DATA_HOME=str(self.home / "data"),
                        XDG_CONFIG_HOME=str(self.home / "config"), XDG_STATE_HOME=str(self.home / "state"),
                        XDG_CACHE_HOME=str(self.home / "cache"), QT_PLUGIN_PATH=str(self.home / "plugins"))
        (self.home / "config").mkdir()
        (self.home / "config/user-dirs.dirs").write_text('XDG_DESKTOP_DIR="' + str(self.home / "Desktop") + '"\n')
        self.config = self.home / "config/plasma-org.kde.plasma.desktop-appletsrc"
        self.config.write_text('[ActionPlugins][0]\nRightButton;NoModifier=org.kde.switchdesktop\n')
        shutil.copytree(ROOT / "resources/desktop-icons", self.home / "data/winixdesktop/desktop-icons")
        self.local = self.home / "data/winixdesktop/plugins/plasma/containmentactions" / PLUGIN.name
        self.local.parent.mkdir(parents=True)
        self.bin = self.home / "bin"
        self.bin.mkdir()
        (self.bin / "systemctl").write_text(
            '#!/bin/sh\ncase "$*" in *show*) if [ -f "' + str(self.home / "no-service") +
            '" ]; then echo not-found; else echo loaded; fi; exit 0;; *is-active*) exit 0;; esac\n'
            'test ! -f "' + str(self.home / "restart-fails") + '"\n')
        (self.bin / "systemctl").chmod(0o755)
        self.env["PATH"] = str(self.bin) + ":" + os.environ["PATH"]

    def call(self, *args):
        return subprocess.run([str(CLI), *args], env=self.env, capture_output=True, text=True, timeout=25)

    def test_alternate_qt_layout(self):
        # Same source handles Fedora-style, Debian-style and custom prefixes.
        for layout in ("lib64/qt6/plugins", "lib/x86_64-linux-gnu/qt6/plugins", "custom/plugins"):
            directory = self.home / layout
            target = directory / "plasma/containmentactions" / PLUGIN.name
            target.parent.mkdir(parents=True)
            copy_bundle(PLUGIN, target)
            self.env["QT_PLUGIN_PATH"] = str(directory)
            result = self.call("--check")
            self.assertEqual(result.returncode, 0, result.stderr + result.stdout)
            report = json.loads(result.stdout)
            self.assertTrue(report["loadable"])
            self.assertEqual(Path(report["plugin"]), target)
            self.assertIn(str(directory), report["plugin_paths"])

    def test_check_is_read_only(self):
        copy_bundle(PLUGIN, self.local)
        before = self.config.read_bytes()
        result = self.call("--check")
        self.assertEqual(result.returncode, 0, result.stderr + result.stdout)
        self.assertEqual(self.config.read_bytes(), before)
        self.assertFalse((self.home / "state").exists())
        self.assertFalse((self.home / "Desktop").exists())

    def test_tampered_core_is_rejected_before_activation(self):
        copy_bundle(PLUGIN, self.local)
        directory = self.local.parent / 'winixdesktop'
        manifest = json.loads((directory / 'bundle.json').read_text())
        (directory / manifest['core']['file']).resolve().write_bytes(b'invalid core')
        before = self.config.read_bytes()
        result = self.call('--enable', '--no-restart')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('manifest', result.stderr)
        self.assertEqual(self.config.read_bytes(), before)

    def test_unknown_bundle_version_is_rejected(self):
        copy_bundle(PLUGIN, self.local)
        path = self.local.parent / 'winixdesktop/bundle.json'
        manifest = json.loads(path.read_text());manifest['version'] = '999.0'
        path.write_text(json.dumps(manifest))
        result = self.call('--check')
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(json.loads(result.stdout)['loadable'])

    def test_dispatcher_and_probe_have_no_plasma_dependency(self):
        for path in [PLUGIN, HELPER, PLUGIN.parent / 'winixdesktop/libwinixdesktop-core.so.1']:
            dynamic = subprocess.check_output(['readelf', '-d', str(path)], text=True)
            self.assertNotIn('Shared library: [libPlasma', dynamic)

    def test_qt_container_implementations_do_not_escape_components(self):
        # Qt 6.11 changed QPodArrayOps' private layout. Exporting an older
        # instantiation lets the other SDK's inline helper interpose on it and
        # crashes even though all public Qt interfaces remain ABI compatible.
        bundle = PLUGIN.parent / 'winixdesktop'
        for path in [PLUGIN, bundle / 'libwinixdesktop-core.so.1', *sorted((bundle / 'adapters').glob('*.so'))]:
            symbols = subprocess.check_output(['nm', '-D', '-C', '--defined-only', str(path)], text=True)
            self.assertNotIn('QtPrivate::QPodArrayOps<', symbols, str(path))
            self.assertNotIn('QArrayDataPointer<', symbols, str(path))

    def test_incompatible_local_plugin_is_not_hidden(self):
        self.local.write_text("invalid ELF\n")
        fallback = self.home / "plugins/plasma/containmentactions" / PLUGIN.name
        fallback.parent.mkdir(parents=True)
        copy_bundle(PLUGIN, fallback)
        before = self.config.read_bytes()
        report = json.loads(self.call("--check").stdout)
        self.assertFalse(report["loadable"])
        self.assertEqual(Path(report["plugin"]), self.local)
        result = self.call("--enable", "--no-restart")
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.config.read_bytes(), before)
        self.assertFalse((self.home / "state/winixdesktop/integration.json").exists())
        self.assertFalse((self.home / "Desktop").exists())

    def test_restart_failure_restores_config_and_state(self):
        copy_bundle(PLUGIN, self.local)
        state = self.home / "state/winixdesktop/integration.json"
        state.parent.mkdir(parents=True)
        state.write_text('{"initialized": true}\n')
        before = self.config.read_bytes(), state.read_bytes()
        (self.home / "restart-fails").touch()
        result = self.call("--enable")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("restored", result.stderr)
        self.assertEqual((self.config.read_bytes(), state.read_bytes()), before)
        self.assertFalse((self.home / "Desktop").exists())

    def test_unavailable_service_does_not_write(self):
        copy_bundle(PLUGIN, self.local)
        before = self.config.read_bytes()
        (self.home / "no-service").touch()
        result = self.call("--enable")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("--no-restart", result.stderr)
        self.assertEqual(self.config.read_bytes(), before)
        self.assertFalse((self.home / "Desktop").exists())

    def test_explicit_deferred_activation_and_restore(self):
        copy_bundle(PLUGIN, self.local)
        self.assertEqual(self.call("--enable", "--no-restart").returncode, 0)
        self.assertTrue(json.loads(self.call("--status").stdout)["enabled"])
        self.assertEqual(self.call("--disable", "--no-restart").returncode, 0)
        self.assertEqual(json.loads(self.call("--status").stdout)["plugin"], "org.kde.switchdesktop")

    def test_disable_still_works_without_runtime_helper(self):
        copy_bundle(PLUGIN, self.local)
        self.assertEqual(self.call("--enable", "--no-restart").returncode, 0)
        self.env["WINIX_DESKTOP_RUNTIME"] = str(self.home / "missing-helper")
        self.assertEqual(self.call("--disable", "--no-restart").returncode, 0)
        self.assertEqual(json.loads(self.call("--status").stdout)["plugin"], "org.kde.switchdesktop")

    def test_failed_first_activation_restores_default(self):
        copy_bundle(PLUGIN, self.local)
        self.config.unlink()
        (self.home / "restart-fails").touch()
        self.assertNotEqual(self.call("--enable").returncode, 0)
        self.assertEqual(json.loads(self.call("--status").stdout)["plugin"], "org.kde.contextmenu")
        self.assertNotIn("RightButton;NoModifier=", self.config.read_text())
        self.assertFalse((self.home / "state/winixdesktop/integration.json").exists())


if __name__ == "__main__":
    unittest.main()
