#!/usr/bin/python3
"""Observe automatic Trash artwork changes using KIO in a private Plasma session."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

if os.environ.get("WINIX_DESKTOP_ISOLATED_QA") != "1":
    raise SystemExit("Use tests/run-nested.py with the trash suite.")
root = Path(__file__).resolve().parents[1]
qa = Path(os.environ["WINIX_DESKTOP_QA_DIR"])
for name in ("HOME", "XDG_DATA_HOME", "XDG_CONFIG_HOME", "XDG_STATE_HOME", "XDG_RUNTIME_DIR"):
    assert Path(os.environ[name]).resolve().is_relative_to(qa)
after_restart = "--after-restart" in sys.argv
cli = Path.home() / ".local/bin/winix-desktop"
data = Path(os.environ["XDG_DATA_HOME"])
artwork = data / "winixdesktop/desktop-icons"
shortcut = qa / "Desktop/org.winix.Desktop.Trash.desktop"
fixture = qa / "Winix-Desktop-QA-Trash.txt"
restored = qa / "restored-trash-fixture.txt"
contents = "Disposable native Trash icon test.\n"
trashed_url = "trash:/0-" + fixture.name

def run(*args):
    return subprocess.check_output(list(map(str, args)), text=True, stderr=subprocess.PIPE, timeout=20).strip()

def inspect():
    return json.loads(run("qdbus6", "org.kde.plasmashell", "/WinixDesktop",
                         "org.kde.plasmashell.WinixDesktop.DesktopPlugin.desktopViewState"))

def wait_icon(name):
    state = {}
    for _ in range(120):
        try:
            state = inspect()
            icon = next((item.get("icon") for item in state.get("items", [])
                         if item["url"] == "desktop:/" + shortcut.name), None)
            if icon == str(artwork / name):
                return state
        except (ValueError, subprocess.SubprocessError):
            pass
        time.sleep(.1)
    (qa / "failed-trash-state.json").write_text(json.dumps(state, indent=2) + "\n")
    raise AssertionError((name, state))

def capture(name):
    time.sleep(.4)
    assert run("qdbus6", "org.kde.plasmashell", "/WinixDesktop",
               "org.kde.plasmashell.WinixDesktop.DesktopPlugin.capture", qa / name, "desktop") == "true"

def stable(state):
    # Native startup font metrics can change cell height independently of Trash.
    # Persisted grid slots and display settings express the placement contract.
    return {key: state[key] for key in ("slots", "arrangement", "alignment", "iconSize", "iconsWanted")}

if not after_restart:
    cli.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(root / "tools/winix-desktop", cli)
    cli.chmod(0o755)
    shutil.copytree(root / "resources/desktop-icons", artwork, dirs_exist_ok=True)
    (Path(os.environ["XDG_STATE_HOME"]) / "winixdesktop/desktop-icons.json").unlink(missing_ok=True)
    run(cli, "--setup-desktop-icons")
    initial = wait_icon("trash-empty.svg")
    for _ in range(100):
        initial = inspect()
        if initial.get("slots", {}).get("desktop:/" + shortcut.name) == 2:
            break
        time.sleep(.1)
    (qa / "initial-trash-layout.json").write_text(json.dumps(stable(initial), indent=2) + "\n")
    capture("trash-empty.png")
    assert not run("kioclient", "--noninteractive", "ls", "trash:/").strip(".\n")
else:
    initial = wait_icon("trash-full.svg")
    capture("trash-full-after-restart.png")

shortcut_hash = hashlib.sha256(shortcut.read_bytes()).hexdigest()
layout = json.loads((qa / "initial-trash-layout.json").read_text())
if after_restart:
    assert stable(initial) == layout
    for geometry in initial["geometry"].values():
        assert geometry["x"] == 0 and geometry["y"] == geometry["index"] * initial["view.cellHeight"]
    (qa / "trash-restart-layout.json").write_text(json.dumps(initial, indent=2) + "\n")
else:
    assert stable(initial) == layout

def fill():
    fixture.write_text(contents)
    run("kioclient", "--noninteractive", "move", fixture, "trash:/")
    assert not fixture.exists()
    assert (data / "Trash/files" / fixture.name).read_text() == contents
    state = wait_icon("trash-full.svg")
    assert stable(state) == layout
    assert hashlib.sha256(shortcut.read_bytes()).hexdigest() == shortcut_hash

def restore():
    run("kioclient", "--noninteractive", "move", trashed_url, restored)
    assert restored.read_text() == contents
    assert not (data / "Trash/files" / fixture.name).exists()
    state = wait_icon("trash-empty.svg")
    assert stable(state) == layout
    assert hashlib.sha256(shortcut.read_bytes()).hexdigest() == shortcut_hash
    restored.unlink()

if not after_restart:
    fill()
    capture("trash-full.png")
    restore()
    capture("trash-empty-restored.png")
    fill()  # Leave this one owned fixture for the second Plasma process.
else:
    restore()
    capture("trash-empty-after-restart.png")

results = json.loads((qa / "results.json").read_text())
results.append("Native Trash: " + ("full icon survives Plasma restart, restoring the owned fixture returns to empty."
               if after_restart else "empty/full/empty/full updates automatically without Refresh or shortcut rewrites; icon positions retained."))
(qa / "results.json").write_text(json.dumps(results, indent=2) + "\n")
