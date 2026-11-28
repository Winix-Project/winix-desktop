#!/usr/bin/python3
"""Verify the initial left-hand icon column in a private native Plasma desktop."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

if os.environ.get("WINIX_DESKTOP_ISOLATED_QA") != "1":
    raise SystemExit("Run tests/run-nested.py to use an isolated desktop session.")
root = Path(__file__).resolve().parents[1]
qa = Path(os.environ["WINIX_DESKTOP_QA_DIR"])
cli = Path.home() / ".local/bin/winix-desktop"
after_restart = "--after-restart" in sys.argv
fixture = qa / "Desktop/untouched-column-item.txt"
if not after_restart:
    fixture.write_text("Existing desktop item, preserved by initial icon layout.\n")
    cli.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(root / "tools/winix-desktop", cli)
    cli.chmod(0o755)
    artwork = Path(os.environ["XDG_DATA_HOME"]) / "winixdesktop/desktop-icons"
    shutil.copytree(root / "resources/desktop-icons", artwork, dirs_exist_ok=True)
    statefile = Path(os.environ["XDG_STATE_HOME"]) / "winixdesktop/desktop-icons.json"
    statefile.unlink(missing_ok=True)
    subprocess.run([str(cli), "--setup-desktop-icons"], check=True)
command = ["qdbus6", "org.kde.plasmashell", "/WinixDesktop", "org.kde.plasmashell.WinixDesktop.DesktopPlugin."]
def call(method, *arguments):
    return subprocess.check_output([*command[:-1], command[-1] + method, *map(str, arguments)], text=True, stderr=subprocess.DEVNULL, timeout=5).strip()

names = ["This PC", "Home folder", "Recycle Bin", "Settings"]
def correctly_arranged(state):
    geometry = state.get("geometry", {})
    return (state.get("arrangement") == 1 and state.get("alignment") == 0
            and state.get("modelSettings", {}).get("sortMode") == -1
            and state.get("view.flow") == "FlowTopToBottom"
            and state.get("view.layoutDirection") == "LeftToRight"
            and all(geometry.get(name, {}).get("index") == index
                    and geometry[name]["x"] == 0
                    and geometry[name]["y"] == index * state["view.cellHeight"]
                    for index, name in enumerate(names)))

def wait_for(predicate):
    state = {}
    for _ in range(200):
        try:
            state = json.loads(call("desktopViewState"))
            if predicate(state):
                return state
        except (ValueError, subprocess.SubprocessError):
            pass
        time.sleep(.1)
    (qa / "failed-icon-column-state.json").write_text(json.dumps(state, indent=2) + "\n")
    raise AssertionError(state)

state = wait_for(correctly_arranged)
assert state["iconSize"] == (1 if after_restart else 2), state
view_actions = json.loads(call("inspect"))[0]["children"]
assert next(action for action in view_actions if action["id"] ==
            ("view.size.1" if after_restart else "view.size.2"))["checked"]
assert {item["name"] for item in state["items"]} == {*names, fixture.name}
assert state["view.visible"] and state["modelRows"] == 5
assert fixture.read_text() == "Existing desktop item, preserved by initial icon layout.\n"
assert state["slots"]["desktop:/" + fixture.name] >= 4

if not after_restart:
    url = "desktop:/org.winix.Desktop.ThisPC.desktop"
    assert call("moveTestIcon", state["slots"][url], 8) == "true"
    wait_for(lambda value: value.get("slots", {}).get(url) == 8)
    subprocess.run([str(cli), "--setup-desktop-icons", "--first-login"], check=True)
    time.sleep(.4)
    assert json.loads(call("desktopViewState"))["slots"][url] == 8
    subprocess.run([str(cli), "--arrange-desktop-icons"], check=True)
    state = wait_for(correctly_arranged)

time.sleep(.4)
suffix = "-after-restart" if after_restart else ""
assert call("capture", qa / ("desktop-initial-icons" + suffix + ".png"), "desktop") == "true"
(qa / ("desktop-initial-icons-state" + suffix + ".json")).write_text(json.dumps(state, indent=2) + "\n")
if not after_restart:
    # A later native size choice must survive setup and a new Plasma process.
    assert call("activate", "view.size.1") == "true"
    wait_for(lambda value: value.get("iconSize") == 1)
    subprocess.run([str(cli), "--setup-desktop-icons", "--first-login"], check=True)
    time.sleep(.4)
    assert json.loads(call("desktopViewState"))["iconSize"] == 1
results = json.loads((qa / "results.json").read_text())
results.append("Left column: This PC, Home folder, Recycle Bin, Settings. " +
               ("Order survives Plasma restart." if after_restart else
                "Existing files retained; repeated setup preserves a manual move; explicit arrangement restores the column."))
results.append("User-selected Very Small survives a Plasma restart." if after_restart else
               "Initial Small is checked; repeated setup retains a later Very Small choice.")
(qa / "results.json").write_text(json.dumps(results, indent=2) + "\n")
