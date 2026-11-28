#!/usr/bin/python3
"""Verify activation rollback against real KConfig in a disposable profile."""
import json
import os
from pathlib import Path
import subprocess
import tempfile
import shutil
import sys
from bundle_fixture import copy_bundle

root=Path(__file__).resolve().parents[1]
(root/"work/qa").mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory(prefix="winixdesktop-config-",dir=root/"work/qa") as temporary:
    env=dict(os.environ,XDG_CONFIG_HOME=temporary+"/config",XDG_STATE_HOME=temporary+"/state",XDG_DATA_HOME=temporary+"/data")
    plugin=Path(temporary)/"data/winixdesktop/plugins/plasma/containmentactions/org.winix.desktop.contextmenu.so"
    plugin.parent.mkdir(parents=True)
    copy_bundle(sys.argv[1],plugin)
    artwork=Path(temporary)/"data/winixdesktop/desktop-icons"
    shutil.copytree(root/"resources/desktop-icons",artwork)
    desktop=Path(temporary)/"Desktop"
    (Path(temporary)/"config").mkdir()
    (Path(temporary)/"config/user-dirs.dirs").write_text('XDG_DESKTOP_DIR="'+str(desktop)+'"\n')
    cli=["/usr/bin/python3",str(root/"tools/winix-desktop")]
    def run(*args):return subprocess.check_output([*args],env=env,text=True)
    def choose(value):
        run("kwriteconfig6","--file","plasma-org.kde.plasma.desktop-appletsrc","--group","ActionPlugins","--group","0","--key","RightButton;NoModifier",value)
    def selected():return json.loads(run(*cli,"--status"))["plugin"]
    choose("org.kde.contextmenu")
    jobs = [subprocess.Popen([*cli,"--initialize","--no-restart"], env=env,
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE) for _ in range(4)]
    for job in jobs:
        output, error = job.communicate(timeout=15)
        assert job.returncode == 0, (output, error)
    assert selected()=="org.winix.desktop.contextmenu"
    run(*cli,"--disable","--no-restart")
    assert selected()=="org.kde.contextmenu"
    run(*cli,"--initialize","--no-restart")
    assert selected()=="org.kde.contextmenu"
    run(*cli,"--enable","--no-restart")
    choose("org.kde.switchdesktop")
    run(*cli,"--disable","--no-restart")
    assert selected()=="org.kde.switchdesktop"
    run(*cli,"--initialize","--no-restart")
    assert selected()=="org.kde.switchdesktop", "Initialization must retain a disabled choice"
    # An installation predating the persistent marker also keeps its menu.
    (Path(temporary)/"state/winixdesktop/integration.json").unlink()
    run(*cli,"--initialize","--no-restart")
    assert selected()=="org.kde.switchdesktop"
    run(*cli,"--enable","--no-restart")
    run(*cli,"--disable","--no-restart")
    assert selected()=="org.kde.switchdesktop"
print("Activation, rollback and preservation of later user selections passed.")
