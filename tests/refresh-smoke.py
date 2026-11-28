#!/usr/bin/python3
"""Prove native Refresh repairs a stale view and retains Plasma icon layout.

Only runs inside run-nested.py's disposable compositor, bus and desktop.
Automatic directory watching is paused to distinguish Refresh from auto-update.
"""
import json
import os
from pathlib import Path
import subprocess
import time
import uuid

if os.environ.get("WINIX_DESKTOP_ISOLATED_QA") != "1":
    raise SystemExit("Run tests/run-nested.py to use an isolated desktop session.")

root = Path(__file__).resolve().parents[1]
qa = Path(os.environ["WINIX_DESKTOP_QA_DIR"])
desktop = Path(subprocess.check_output(["xdg-user-dir", "DESKTOP"], text=True).strip())
inputtool = root / "work/qa/input/wayland-input"
prefix = "Winix-Desktop-QA-Refresh-" + uuid.uuid4().hex[:8] + "-"
paths = {key: desktop / (prefix + key + ".txt") for key in
         ["a-anchor", "z-anchor", "m-edit", "r-remove", "n-new", "q-renamed", "h-hidden", "k-key"]}
results = []
evidence = {}
notifier_paused = False


def desktop_notifier(method, *args):
    return subprocess.check_output(["qdbus6", "org.kde.kded6", "/kded",
        "org.kde.kded6." + method, *args], text=True, timeout=8).strip()


def pause_updates():
    global notifier_paused
    assert call("setTestAutoUpdate", "false") == "true"
    # Listing desktop:/ can load this module again on demand. Pause it before
    # each negative control, restoring it in finally when the test ends.
    if "desktopnotifier" in desktop_notifier("loadedModules").splitlines():
        assert desktop_notifier("unloadModule", "desktopnotifier") == "true"
        notifier_paused = True
    time.sleep(1.2)  # Drain previously queued KIO updates.
    return state()


def call(method, *args):
    return subprocess.check_output([
        "qdbus6", "org.kde.plasmashell", "/WinixDesktop",
        "org.kde.plasmashell.WinixDesktop.DesktopPlugin." + method, *map(str, args)
    ], text=True, timeout=8).strip()


def state():
    return json.loads(call("desktopViewState"))


def wait_for(predicate, label):
    deadline = time.monotonic() + 12
    while time.monotonic() < deadline:
        if predicate():
            return
        time.sleep(.1)
    raise AssertionError(label)


def items(snapshot):
    return {item["name"]: item for item in snapshot["items"]}


def preferences(snapshot):
    return {"settings": {key: value for key, value in snapshot["settings"].items() if key != "positions"},
            "modelSettings": snapshot["modelSettings"], "visible": snapshot["view.visible"],
            "iconsWanted": snapshot["iconsWanted"]}


def unchanged(before, after, names=None):
    assert preferences(before) == preferences(after), ("preferences changed", before, after)
    if names is None:
        assert before["slots"] == after["slots"], ("grid order changed", before, after)
        assert before["geometry"] == after["geometry"], ("icon geometry changed", before, after)
        assert before["settings"].get("positions") == after["settings"].get("positions")
    else:
        for name in names:
            url = items(before)[name]["url"]
            assert before["slots"][url] == after["slots"][url], ("anchor slot changed", name)
            assert before["geometry"][name] == after["geometry"][name], ("anchor geometry changed", name)


def refresh_from_menu():
    call("inspect")
    assert call("showMenu", 700, 250) == "true"
    wait_for(lambda: state()["menuVisible"], "actual native popup")
    # Select the real Refresh row through compositor input. Keyboard navigation
    # avoids assuming a compositor-chosen popup position on Wayland.
    for key in [102, 108, 108, 28]:  # Home, Down, Down, Enter
        subprocess.run([str(inputtool), "key", str(key)], check=True)
    wait_for(lambda: not state()["menuVisible"], "Refresh selection closes the menu")


initial = state()
try:
    call("closeMenu")
    call("inspect")
    assert next(a for a in json.loads(call("inspect")) if a["id"] == "refresh")["enabled"]
    if not initial["iconsWanted"]:
        assert call("activate", "view.icons") == "true"
    wait_for(lambda: state().get("modelRows") == 0, "empty disposable desktop")
    for key in ["a-anchor", "z-anchor", "m-edit", "r-remove"]:
        paths[key].write_text("Original " + key + "\n")
    assert call("activate", "refresh") == "true"
    wait_for(lambda: len(items(state())) == 4 and state()["listingFinished"], "initial fixtures")
    assert call("setTestSort", -1) == "true"
    wait_for(lambda: state()["modelSettings"]["sortMode"] == -1, "native manual ordering")
    for key, target in [("a-anchor", 9), ("z-anchor", 12)]:
        url = items(state())[paths[key].name]["url"]
        assert call("moveTestIcon", state()["slots"][url], target) == "true"
        wait_for(lambda: state()["slots"].get(url) == target, "manual anchor position")
    anchors = [paths[key].name for key in ["a-anchor", "z-anchor"]]
    wait_for(lambda: all(name in state()["geometry"] for name in anchors), "actual delegate geometry")
    call("closeMenu")
    time.sleep(.3)
    before = state()
    evidence["manual-before"] = before
    assert call("capture", qa / "refresh-manual-before.png", "desktop") == "true"
    before = pause_updates()
    paths["n-new"].write_text("New while directory watching is paused.\n")
    time.sleep(1)
    assert items(state()) == items(before), "negative control: watcher must leave the view stale"
    refresh_from_menu()
    wait_for(lambda: paths["n-new"].name in items(state()) and state()["listingFinished"], "menu selection lists new file")
    unchanged(before, state(), anchors)
    evidence["manual-after-add"] = state()
    assert call("capture", qa / "refresh-manual-after.png", "desktop") == "true"
    results.append("Actual Wayland menu activation repairs a stale listing with auto-update disabled; manual anchor slots and geometry survive.")

    before = pause_updates()
    paths["m-edit"].rename(paths["q-renamed"])
    paths["q-renamed"].write_text("Updated metadata through native directory refresh.\n" * 100)
    paths["r-remove"].unlink()
    time.sleep(1)
    assert items(state()) == items(before), "rename/delete must remain stale until Refresh"
    assert call("activate", "refresh") == "true"
    expected = {paths[key].name for key in ["a-anchor", "z-anchor", "n-new", "q-renamed"]}
    wait_for(lambda: set(items(state())) == expected and state()["listingFinished"], "rename and deletion reconciled")
    wait_for(lambda: items(state())[paths["q-renamed"].name]["bytes"] == paths["q-renamed"].stat().st_size,
             "changed size metadata")
    unchanged(before, state(), anchors)
    before = state()
    for _ in range(6):
        call("inspect")
        assert call("activate", "refresh") == "true"
        wait_for(lambda: state()["listingFinished"], "repeated native refresh finishes")
    unchanged(before, state())
    evidence["manual-after-repeat"] = state()
    results.append("Refresh reconciles rename, deletion and changed byte size; repeated refreshes preserve all slots, geometry and saved positions.")

    assert call("setTestSort", 0) == "true"
    wait_for(lambda: state()["modelSettings"]["sortMode"] == 0, "native name sorting")
    for command in ["view.size.2", "view.align.right", "view.locked", "view.previews"]:
        call("inspect")
        assert call("activate", command) == "true"
    time.sleep(.4)
    before = state()
    assert list(items(before)) == sorted(items(before)), "native name order"
    assert call("activate", "refresh") == "true"
    wait_for(lambda: state()["listingFinished"], "sorted refresh finishes")
    unchanged(before, state())
    evidence["sorted-settings-before"] = before
    evidence["sorted-settings-after"] = state()
    results.append("Name sort order, right alignment, icon size, Locked, previews, filters and configured URL survive Refresh.")

    call("closeMenu")
    subprocess.run([str(inputtool), "1100", "700", "272"], check=True)
    before = pause_updates()
    paths["k-key"].write_text("F5 must use Plasma's existing keyboard handler.\n")
    time.sleep(1)
    assert items(state()) == items(before), "F5 negative control"
    subprocess.run([str(inputtool), "key", "63"], check=True)  # Linux KEY_F5
    wait_for(lambda: paths["k-key"].name in items(state()) and state()["listingFinished"], "native F5 refresh")
    assert preferences(before) == preferences(state())
    results.append("Native Wayland F5 repairs a separate stale listing without adding a plugin shortcut.")

    call("inspect")
    assert call("activate", "view.icons") == "true"
    wait_for(lambda: not state()["view.visible"], "icons hidden")
    before = pause_updates()
    paths["h-hidden"].write_text("Refresh must retain the hidden-icon preference.\n")
    time.sleep(1)
    assert items(state()) == items(before), "hidden negative control"
    refresh_from_menu()
    wait_for(lambda: paths["h-hidden"].name in items(state()) and state()["listingFinished"], "hidden model updated")
    assert preferences(before) == preferences(state())
    assert not state()["view.visible"] and not state()["iconsWanted"]
    evidence["hidden-after"] = state()
    assert call("capture", qa / "refresh-icons-hidden.png", "desktop") == "true"
    results.append("Refresh works with desktop icons hidden and retains visibility and all display preferences.")
    (qa / "refresh-evidence.json").write_text(json.dumps(evidence, indent=2) + "\n")
    previous = json.loads((qa / "results.json").read_text())
    (qa / "results.json").write_text(json.dumps(previous + results, indent=2) + "\n")
    print("\n".join(results))
except Exception:
    (qa / "refresh-failed-state.json").write_text(json.dumps(state(), indent=2) + "\n")
    (qa / "refresh-evidence.json").write_text(json.dumps(evidence, indent=2) + "\n")
    raise
finally:
    call("closeMenu")
    assert call("setTestAutoUpdate", "true") == "true"
    if notifier_paused:
        assert desktop_notifier("loadModule", "desktopnotifier") == "true"
    call("inspect")
    for command, key in [("view.locked", "locked"), ("view.previews", "previews")]:
        if state()[key] != initial[key]:
            call("activate", command)
    call("activate", "view.size." + str(initial["iconSize"]))
    call("activate", "view.align." + ("right" if initial["alignment"] else "left"))
    call("setTestSort", initial["modelSettings"]["sortMode"])
    if state()["iconsWanted"] != initial["iconsWanted"]:
        call("activate", "view.icons")
    for path in paths.values():
        path.unlink(missing_ok=True)
