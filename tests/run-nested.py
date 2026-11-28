#!/usr/bin/python3
"""Launch isolated, headless Plasma for actual Wayland input and file-operation QA."""
import os
from pathlib import Path
import shutil
import subprocess
from bundle_fixture import copy_bundle
root=Path(__file__).resolve().parents[1]
build=Path(os.environ.get("WINIX_DESKTOP_QA_BUILD",str(root/"work/build"))).resolve()
if "WINIX_DESKTOP_ENABLE_DIAGNOSTICS:BOOL=ON" not in (build/"CMakeCache.txt").read_text():
    raise SystemExit("Configure work/build with WINIX_DESKTOP_ENABLE_DIAGNOSTICS=ON first.")
inputdir=root/"work/qa/input"
inputdir.mkdir(parents=True,exist_ok=True)
qdbus = shutil.which("qdbus6") or shutil.which("qdbus-qt6")
if not qdbus:
    raise SystemExit("Install the distribution's Qt 6 qdbus tool for native QA.")
testbin = inputdir / "bin"
testbin.mkdir(exist_ok=True)
alias = testbin / "qdbus6"
alias.unlink(missing_ok=True)
alias.symlink_to(qdbus)
subprocess.run(["wayland-scanner","client-header",str(root/"tests/protocols/fake-input.xml"),str(inputdir/"fake-input-client.h")],check=True)
subprocess.run(["wayland-scanner","private-code",str(root/"tests/protocols/fake-input.xml"),str(inputdir/"fake-input-protocol.c")],check=True)
subprocess.run(["cc","-o",str(inputdir/"wayland-input"),"-I"+str(inputdir),str(root/"tests/wayland-input.c"),str(inputdir/"fake-input-protocol.c"),"-lwayland-client","-lm"],check=True)
qa=Path(os.environ.get("WINIX_DESKTOP_QA_DIR",str(root/"work/qa/nested"))).resolve()
if not qa.is_relative_to(root/"work"):
    raise SystemExit("The disposable QA directory must be inside this project's work/ directory.")
# A repeated run must not recover Klipper history, Trash or activation state
# from an earlier disposable session. Receipts outside these profiles remain.
for folder in ["Desktop","home","config","data","cache","state","runtime","plugins"]:
    path=qa/folder
    if path.is_symlink():path.unlink()
    elif path.exists():shutil.rmtree(path)
(qa/"results.json").unlink(missing_ok=True)
for folder in ["home","config","data/applications","cache","Desktop","runtime","plugins/plasma/containmentactions"]:
    (qa/folder).mkdir(parents=True,exist_ok=True)
(qa/"runtime").chmod(0o700)
if os.environ.get("WINIX_DESKTOP_QA_SESSION_CONFIG") == "1":
    source_config=Path(os.environ.get("XDG_CONFIG_HOME",str(Path.home()/".config")))
    for name in ["kdeglobals","mimeapps.list","kservicemenurc"]:
        if (source_config/name).exists():shutil.copy2(source_config/name,qa/"config"/name)
plugin="org.winix.desktop.contextmenu.so"
copy_bundle(build/plugin,qa/"plugins/plasma/containmentactions"/plugin)
(qa/"config/user-dirs.dirs").write_text('XDG_DESKTOP_DIR="'+str(qa/"Desktop")+'"\n')
(qa/"config/ksmserverrc").write_text('[General]\nloginMode=emptySession\n')
(qa/"config/kwalletrc").write_text('[Wallet]\nEnabled=false\n')
(qa/"config/kxkbrc").write_text('[Layout]\nUse=true\nLayoutList=us\nVariantList=\nModel=pc105\nSwitchMode=Global\n')
(qa/"config/plasma-welcomerc").write_text('[General]\nShouldShow=false\n')
if os.environ.get('WINIX_DESKTOP_QA_SYSTEM')=='1':
    (qa/'config/winixdesktoprc').write_text('[Appearance]\nMode=System\n[Experience]\nFullItemSelection=false\n')
for source in Path('/etc/xdg/autostart').glob('*.desktop'):
    target=qa/'config/autostart'/source.name;target.parent.mkdir(parents=True,exist_ok=True)
    target.write_text('[Desktop Entry]\nType=Application\nName=Disabled in isolated QA\nHidden=true\n')
(qa/"config/plasma-org.kde.plasma.desktop-appletsrc").write_text(
    '[ActionPlugins][0]\nRightButton;NoModifier=org.winix.desktop.contextmenu\n')
inputtool=root/"work/qa/input/wayland-input"
(qa/"data/applications/org.winix.Desktop.QAInput.desktop").write_text(
    '[Desktop Entry]\nType=Application\nName=Winix Desktop QA Input\nExec='+str(inputtool)+
    '\nNoDisplay=true\nX-KDE-Wayland-Interfaces=org_kde_kwin_fake_input\n')
env=dict(os.environ,PATH=str(testbin)+":"+os.environ["PATH"],HOME=str(qa/"home"),XDG_CONFIG_HOME=str(qa/"config"),XDG_DATA_HOME=str(qa/"data"),
    XDG_CACHE_HOME=str(qa/"cache"),XDG_STATE_HOME=str(qa/"state"),XDG_RUNTIME_DIR=str(qa/"runtime"),QT_PLUGIN_PATH=str(qa/"plugins"),
    WINIX_DESKTOP_DIAGNOSTICS="1",WINIX_DESKTOP_QA_DIR=str(qa),WINIX_DESKTOP_QA_BUILD=str(build),WINIX_DESKTOP_ISOLATED_QA="1",QT_QPA_PLATFORM="wayland",KWIN_COMPOSE="Q",
    # KDE's development escape hatch authorizes our fake input client only in
    # this newly spawned headless test compositor. Never installed as a setting.
    KWIN_WAYLAND_NO_PERMISSION_CHECKS="1",QT_QUICK_BACKEND="software",
    QT_FORCE_STDERR_LOGGING="1",
    XDG_CURRENT_DESKTOP="KDE",XDG_SESSION_DESKTOP="KDE",XDG_SESSION_TYPE="wayland",
    XDG_MENU_PREFIX="plasma-" if Path("/etc/xdg/menus/plasma-applications.menu").is_file() else os.environ.get("XDG_MENU_PREFIX",""))
env.pop("DISPLAY",None)
env.pop("WAYLAND_DISPLAY",None)
session=qa/"session"
session.write_text('#!/bin/sh\nexec /usr/bin/python3 "'+str(root/"tests/nested-session.py")+'"\n')
session.chmod(0o755)
with (qa/"kwin.log").open("w") as log:
    result=subprocess.run(["dbus-run-session","--","kwin_wayland","--virtual","--no-lockscreen","--no-global-shortcuts",
        "--socket","winixdesktop-qa","--width","1280","--height",os.environ.get("WINIX_DESKTOP_QA_HEIGHT","800"),"--scale",os.environ.get("WINIX_DESKTOP_QA_SCALE","1"),"--exit-with-session",str(session)],env=env,
        stdout=log,stderr=subprocess.STDOUT,timeout=int(os.environ.get("WINIX_DESKTOP_QA_TIMEOUT","180")))
print("Nested session exit:",result.returncode)
if result.returncode:raise SystemExit(result.returncode)
if not (qa/"results.json").exists():raise SystemExit(1)
print((qa/"results.json").read_text())
