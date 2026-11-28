#!/usr/bin/python3
"""Session payload for headless KWin; only talks to its private session bus."""
import os
from pathlib import Path
import subprocess
import time
import json
import shlex
root=Path(__file__).resolve().parents[1]
qa=Path(os.environ["WINIX_DESKTOP_QA_DIR"])
subprocess.run(["dbus-update-activation-environment","WAYLAND_DISPLAY","XDG_RUNTIME_DIR","QT_QPA_PLATFORM"],check=True)
with (qa/"plasmashell.log").open("w") as log:
    # Minimal distribution images have no pre-existing KDE application cache.
    # Build it only on this private bus/profile before KWin checks input permissions.
    subprocess.run(["kbuildsycoca6", "--noincremental"], check=True, stdout=log, stderr=subprocess.STDOUT)
    seat = subprocess.Popen([str(root/"work/qa/input/wayland-input"),"hold"],stdout=log,stderr=subprocess.STDOUT) if os.environ.get("WINIX_DESKTOP_QA_SUITE") in ["experience","no-popups","rename","menus"] else None
    service = next((Path(prefix) / "dbus-1/services/org.kde.ActivityManager.service"
                    for prefix in os.environ.get("XDG_DATA_DIRS", "/usr/local/share:/usr/share").split(":")
                    if (Path(prefix) / "dbus-1/services/org.kde.ActivityManager.service").is_file()), None)
    if service is None: raise RuntimeError("Install the Plasma ActivityManager D-Bus service for native QA.")
    executable = next(line.removeprefix("Exec=") for line in service.read_text().splitlines() if line.startswith("Exec="))
    activities=subprocess.Popen(shlex.split(executable),stdout=log,stderr=subprocess.STDOUT)
    # Restore one explicit desktop, without a distribution's default panel and
    # unrelated applets. Their asynchronous readiness must not block Folder View
    # in this private, headless session.
    for _ in range(100):
        activity=subprocess.run(["qdbus6","org.kde.ActivityManager","/ActivityManager/Activities",
                                 "org.kde.ActivityManager.Activities.CurrentActivity"],capture_output=True,text=True)
        if activity.returncode==0 and activity.stdout.strip():break
        time.sleep(.1)
    else:raise RuntimeError("Private activity service not ready")
    config=qa/"config/plasma-org.kde.plasma.desktop-appletsrc"
    if "[Containments]" not in config.read_text():
        with config.open("a") as stream:
            stream.write('\n[Containments][1]\nactivityId='+activity.stdout.strip()+
                         '\nformfactor=0\nimmutability=1\nlastScreen=0\nlocation=0\n'
                         'plugin=org.kde.plasma.folder\nwallpaperplugin=org.kde.color\n')
    plasma=subprocess.Popen(["plasmashell","--no-respawn"],stdout=log,stderr=subprocess.STDOUT)
    try:
        for i in range(100):
            try:
                p=subprocess.run(["qdbus6","org.kde.plasmashell","/WinixDesktop","org.kde.plasmashell.WinixDesktop.DesktopPlugin.inspect"],capture_output=True,timeout=8)
            except subprocess.TimeoutExpired:
                time.sleep(.2)
                continue
            if p.returncode==0 and p.stdout.startswith(b'['):break
            time.sleep(.2)
        else:raise RuntimeError("Nested desktop plugin not ready")
        # Isolate native-input tests from private welcome/session-restore windows.
        # The real drag source and Plasma-owned dialogs remain interactive.
        guard=qa/'desktop-guard.js'
        guard.write_text('''function guard(w) {
            const cls=String(w.resourceClass);
            if (cls === "plasmashell" || cls === "org.kde.plasmashell" || cls === "clipboard-helper" || cls === "winixexplorer" || cls === "org.winix.Explorer" || w.caption === "Winix Desktop QA source") return;
            w.minimized=true;
            w.minimizedChanged.connect(function() { if (!w.minimized) w.minimized=true; });
            if (w.windowShown) w.windowShown.connect(function() { w.minimized=true; });
        }
        workspace.stackingOrder.forEach(guard);
        workspace.windowAdded.connect(guard);
        ''')
        guard_id=subprocess.check_output(['qdbus6','org.kde.KWin','/Scripting','org.kde.kwin.Scripting.loadScript',str(guard),'winix-desktop-guard'],text=True).strip()
        subprocess.run(['qdbus6','org.kde.KWin','/Scripting/Script'+guard_id,'org.kde.kwin.Script.run'],check=True)
        if os.environ.get("WINIX_DESKTOP_QA_SUITE")=="menus":
            subprocess.run(["/usr/bin/python3",str(root/"tests/menu-parity-native.py")],check=True)
            raise SystemExit(0)
        if os.environ.get("WINIX_DESKTOP_QA_SUITE")=="rename":
            subprocess.run(["/usr/bin/python3",str(root/"tests/rename-native.py")],check=True)
            raise SystemExit(0)
        if os.environ.get("WINIX_DESKTOP_QA_SUITE")=="no-popups":
            subprocess.run(["/usr/bin/python3",str(root/"tests/no-popups-native.py")],check=True)
            raise SystemExit(0)
        if os.environ.get("WINIX_DESKTOP_QA_SUITE")=="experience":
            subprocess.run(["/usr/bin/python3",str(root/"tests/experience-native.py")],check=True)
            raise SystemExit(0)
        if os.environ.get("WINIX_DESKTOP_QA_SUITE")=="trash":
            (qa/"results.json").write_text("[]\n")
            subprocess.run(["/usr/bin/python3",str(root/"tests/trash-native.py")],check=True)
            plasma.terminate();plasma.wait(timeout=8)
            plasma=subprocess.Popen(["plasmashell","--no-respawn"],stdout=log,stderr=subprocess.STDOUT)
            subprocess.run(["/usr/bin/python3",str(root/"tests/trash-native.py"),"--after-restart"],check=True)
            raise SystemExit(0)
        if os.environ.get("WINIX_DESKTOP_QA_SUITE")=="arrange":
            subprocess.run(["/usr/bin/python3",str(root/"tests/arrangement-native.py")],check=True)
            raise SystemExit(0)
        if os.environ.get("WINIX_DESKTOP_QA_SUITE")=="desktop-icons":
            (qa/"results.json").write_text("[]\n")
            subprocess.run(["/usr/bin/python3",str(root/"tests/desktop-icons-native.py")],check=True)
            plasma.terminate();plasma.wait(timeout=8)
            plasma=subprocess.Popen(["plasmashell","--no-respawn"],stdout=log,stderr=subprocess.STDOUT)
            subprocess.run(["/usr/bin/python3",str(root/"tests/desktop-icons-native.py"),"--after-restart"],check=True)
            raise SystemExit(0)
        refresh_only=os.environ.get("WINIX_DESKTOP_QA_SUITE")=="refresh"
        view_only=os.environ.get("WINIX_DESKTOP_QA_SUITE")=="view"
        if refresh_only:(qa/"results.json").write_text("[]\n")
        else:subprocess.run(["/usr/bin/python3",str(root/"tests/native-smoke.py")],check=True)
        if not view_only:subprocess.run(["/usr/bin/python3",str(root/"tests/refresh-smoke.py")],check=True)
        plasma.terminate();plasma.wait(timeout=8)
        plasma=subprocess.Popen(["plasmashell","--no-respawn"],stdout=log,stderr=subprocess.STDOUT)
        command=["qdbus6","org.kde.plasmashell","/WinixDesktop","org.kde.plasmashell.WinixDesktop.DesktopPlugin."]
        for i in range(80):
            p=subprocess.run(command[:-1]+[command[-1]+"desktopViewState"],capture_output=True,text=True,timeout=8)
            try:state=json.loads(p.stdout)
            except ValueError:time.sleep(.1);continue
            if state.get("supported") and state["iconsWanted"] is refresh_only and state["view.visible"] is refresh_only:
                break
            time.sleep(.1)
        else:raise RuntimeError("Icon visibility preference not restored after restart")
        subprocess.run(command[:-1]+[command[-1]+"inspect"],capture_output=True,check=True)
        if not refresh_only:subprocess.run(command[:-1]+[command[-1]+"activate","view.icons"],check=True)
        state=json.loads(subprocess.check_output(command[:-1]+[command[-1]+"desktopViewState"],text=True))
        assert state["iconsWanted"] and state["view.visible"]
        results=json.loads((qa/"results.json").read_text())
        results.append("Desktop icon visibility survives a Plasma restart and can be restored afterward.")
        (qa/"results.json").write_text(json.dumps(results,indent=2)+"\n")
    finally:
        if seat:seat.terminate();seat.wait(timeout=5)
        plasma.terminate()
        try:plasma.wait(timeout=5)
        except subprocess.TimeoutExpired:plasma.kill();plasma.wait()
        activities.terminate()
        try:activities.wait(timeout=3)
        except subprocess.TimeoutExpired:activities.kill();activities.wait()
