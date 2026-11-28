#!/usr/bin/python3
"""Check an installed Winix Desktop in disposable profiles, without a live shell."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prefix", type=Path, default=Path("/usr"))
parser.add_argument("--output", type=Path, required=True)
args = parser.parse_args()
prefix = args.prefix.resolve()
cli = prefix / "bin/winix-desktop"
required = [cli, prefix / "bin/winix-desktop-runtime", prefix / "bin/winix-desktop-settings",
            prefix / "share/applications/org.winix.Desktop.desktop"]
for path in required:
    if not path.is_file(): raise SystemExit("Missing installed file: " + str(path))
report = {"schema": 1, "os_release": Path("/etc/os-release").read_text(), "checks": [],
          "installed_sha256": {str(path): hashlib.sha256(path.read_bytes()).hexdigest() for path in required}}
with tempfile.TemporaryDirectory(prefix="winixdesktop-installed-") as temporary:
    home = Path(temporary)
    env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
               XDG_CONFIG_HOME=str(home / "config"), XDG_STATE_HOME=str(home / "state"),
               XDG_CACHE_HOME=str(home / "cache"), QT_QPA_PLATFORM="offscreen")
    env.pop("WINIX_DESKTOP_RUNTIME", None)
    env.pop("QT_PLUGIN_PATH", None)
    env.pop("DBUS_SESSION_BUS_ADDRESS", None)
    (home / "config").mkdir()
    (home / "config/user-dirs.dirs").write_text('XDG_DESKTOP_DIR="' + str(home / "Desktop") + '"\n')
    def run(*arguments):
        return subprocess.check_output([str(cli), *arguments], env=env, text=True, timeout=30)
    runtime = json.loads(run("--check"))
    assert runtime["ready"] and runtime["loadable"], runtime
    assert not (home / "state").exists()
    report["runtime"] = runtime
    plugin = Path(runtime["plugin"])
    report["installed_sha256"][str(plugin)] = hashlib.sha256(plugin.read_bytes()).hexdigest()
    bundle = plugin.parent / "winixdesktop"
    report["bundle"] = json.loads((bundle / "bundle.json").read_text())
    for entry in [report["bundle"]["core"], *report["bundle"]["adapters"]]:
        payload = bundle / entry["file"]
        digest = hashlib.sha256(payload.read_bytes()).hexdigest()
        assert digest == entry["sha256"], str(payload)
        report["installed_sha256"][str(payload)] = digest
    report["checks"].append("Installed plugin loads through the distribution's Qt paths; inspection writes no activation state.")
    run("--initialize", "--no-restart")
    assert json.loads(run("--status"))["enabled"]
    icons = sorted((home / "Desktop").glob("*.desktop"))
    assert len(icons) == 4
    for path in icons:
        icon = next(line[5:] for line in path.read_text().splitlines() if line.startswith("Icon="))
        assert Path(icon).is_file(), icon
    report["checks"].append("First initialization enables the plugin and creates four shortcuts with installed artwork.")
    run("--disable", "--no-restart")
    hashes = {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in icons}
    run("--initialize", "--no-restart")
    assert not json.loads(run("--status"))["enabled"]
    assert hashes == {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in icons}
    report["checks"].append("Disabling restores the native menu; repeated initialization preserves disabling and shortcuts.")
    run("--remove-desktop-icons")
    assert not list((home / "Desktop").glob("*.desktop"))
    report["checks"].append("Explicit shortcut cleanup removes only the generated fixtures.")
report["passed"] = True
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(json.dumps(report, indent=2) + "\n")
print(json.dumps(report, indent=2))
