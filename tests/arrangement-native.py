#!/usr/bin/python3
"""Prove Arrange and Align independently forward Plasma's two native settings."""
import json
import os
from pathlib import Path
import subprocess
import time

if os.environ.get("WINIX_DESKTOP_ISOLATED_QA") != "1":
    raise SystemExit("Run tests/run-nested.py with WINIX_DESKTOP_QA_SUITE=arrange.")
qa = Path(os.environ["WINIX_DESKTOP_QA_DIR"])

def call(method, *args):
    return subprocess.check_output([
        "qdbus6", "org.kde.plasmashell", "/WinixDesktop",
        "org.kde.plasmashell.WinixDesktop.DesktopPlugin." + method, *map(str, args)
    ], text=True, timeout=8).strip()

def state():
    return json.loads(call("desktopViewState"))

def wait_for(predicate, label):
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        if predicate():
            return
        time.sleep(.1)
    raise AssertionError(label)

wait_for(lambda: state().get("supported"), "native desktop view ready")
initial = state()
evidence = []
try:
    for side, direction in [("right", 1), ("left", 0)]:
        before = state()
        assert call("activate", "view.align." + side) == "true"
        wait_for(lambda: state()["alignment"] == direction, "native alignment " + side)
        assert state()["arrangement"] == before["arrangement"]
        assert state()["view.flow"] == before["view.flow"]
        for mode, value, flow in [("horizontal", 0, "FlowLeftToRight"), ("vertical", 1, "FlowTopToBottom")]:
            for _ in range(2):
                assert call("activate", "view.arrange." + mode) == "true"
                wait_for(lambda: state()["arrangement"] == value, "native arrangement " + mode)
                current = state()
                assert current["alignment"] == direction
                assert current["view.flow"] == flow
                assert current["view.layoutDirection"] == ("RightToLeft" if direction else "LeftToRight")
                actions = {a["id"]: a for a in json.loads(call("inspect"))[0]["children"] if not a["separator"]}
                assert actions["view.arrange." + mode]["checked"]
                assert not actions["view.arrange." + ("vertical" if value == 0 else "horizontal")]["checked"]
                assert actions["view.align." + side]["checked"]
            evidence.append({key: current[key] for key in ["arrangement", "alignment", "view.flow", "view.layoutDirection"]})
finally:
    call("activate", "view.arrange." + ("vertical" if initial["arrangement"] else "horizontal"))
    call("activate", "view.align." + ("right" if initial["alignment"] else "left"))
    call("closeMenu")

assert call("capture", qa / "view-corrected.png", "view") == "true"
(qa / "arrangement-evidence.json").write_text(json.dumps(evidence, indent=2) + "\n")
results = ["All four native row/column and left/right combinations passed; Arrange preserves alignment and Align preserves flow, including repeated selection."]
(qa / "results.json").write_text(json.dumps(results, indent=2) + "\n")
print(results[0])
