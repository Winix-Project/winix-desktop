#!/usr/bin/python3
"""Exercise installed desktop setup and rollback in disposable XDG profiles."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

root = Path(__file__).resolve().parents[1]
qa = root / "work/qa"
qa.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix="desktop-icons-", dir=qa) as temporary:
    # Exec must survive both Desktop Entry escaping and application argument parsing.
    profile = Path(temporary) / 'profile space % dollar$ quote" slash\\'
    data, config, state, desktop = (profile / name for name in ("data", "config", "state", "Bureau"))
    for directory in (config, desktop):
        directory.mkdir(parents=True)
    cli = profile / "bin/winix-desktop"
    cli.parent.mkdir()
    shutil.copy2(root / "tools/winix-desktop", cli)
    cli.chmod(0o755)
    artwork = data / "winixdesktop/desktop-icons"
    shutil.copytree(root / "resources/desktop-icons", artwork)
    # The XDG user-dirs file stores shell-escaped quoted paths.
    escaped = str(desktop).replace("\\", "\\\\").replace('"', '\\"').replace("$", "\\$")
    (config / "user-dirs.dirs").write_text('XDG_DESKTOP_DIR="' + escaped + '"\n')
    env = dict(os.environ, HOME=str(profile), XDG_CONFIG_HOME=str(config),
               XDG_STATE_HOME=str(state), XDG_DATA_HOME=str(data), GIO_USE_VFS="local")
    def run(*arguments):
        return subprocess.check_output([str(cli), *arguments], env=env, text=True)
    def entries():
        return sorted(desktop.glob("org.winix.Desktop.*.desktop"))
    def validate(path):
        result = subprocess.run(["desktop-file-validate", str(path)], capture_output=True, text=True)
        # KDE's native EmptyIcon key predates the freedesktop X- naming rule.
        diagnostics = (result.stdout + result.stderr).splitlines()
        allowed = ': error: file contains key "EmptyIcon" in group "Desktop Entry", but keys extending the format should start with "X-"'
        assert not [line for line in diagnostics if not line.endswith(allowed)], diagnostics
        assert result.returncode == 0 or (result.returncode == 1 and len(diagnostics) == 1), diagnostics
    jobs = [subprocess.Popen([str(cli), "--setup-desktop-icons", "--first-login"],
                            env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE) for _ in range(4)]
    for job in jobs:
        output, error = job.communicate(timeout=10)
        assert job.returncode == 0, (output, error)
    assert len(entries()) == 4
    assert len(json.loads((state / "winixdesktop/desktop-icons.json").read_text())["files"]) == 4
    def layout_request():
        return subprocess.check_output(["kreadconfig6", "--file", "winixdesktoprc", "--group", "DesktopLayout", "--key", "Request"], env=env, text=True).strip()
    request = layout_request()
    assert request
    for path in entries():
        assert path.stat().st_mode & 0o111
        validate(path)
    initial = {path: path.read_bytes() for path in entries()}
    run("--setup-desktop-icons")
    assert initial == {path: path.read_bytes() for path in entries()}
    assert layout_request() == request
    run("--arrange-desktop-icons")
    assert layout_request() != request
    trash = desktop / "org.winix.Desktop.Trash.desktop"
    assert "Icon=" + str(artwork / "trash-full.svg").replace("\\", "\\\\") in trash.read_text()
    assert "EmptyIcon=" + str(artwork / "trash-empty.svg").replace("\\", "\\\\") in trash.read_text()
    # Reproduce a managed legacy link and upgrade it without changing the layout.
    new_trash = trash.read_bytes()
    legacy = "\n".join(line for line in trash.read_text().splitlines() if not line.startswith("EmptyIcon=")) + "\n"
    legacy = legacy.replace("trash-full.svg", "trash.svg")
    trash.write_text(legacy)
    statefile = state / "winixdesktop/desktop-icons.json"
    owned = json.loads(statefile.read_text())
    for item in owned["files"]:
        if item["path"] == str(trash):
            item["sha256"] = hashlib.sha256(trash.read_bytes()).hexdigest()
    statefile.write_text(json.dumps(owned))
    request = layout_request()
    run("--setup-desktop-icons")
    assert trash.read_bytes() == new_trash and layout_request() == request
    assert any(item["path"] == str(trash) and item["sha256"] == hashlib.sha256(new_trash).hexdigest()
               for item in json.loads(statefile.read_text())["files"])
    trash.write_bytes(new_trash + b"Comment=User customized trash\n")
    run("--setup-desktop-icons")
    assert trash.read_bytes().endswith(b"Comment=User customized trash\n")
    trash.write_bytes(new_trash)
    assert "URL=" + str(profile.as_uri()).replace("\\", "\\\\") in (desktop / "org.winix.Desktop.Home.desktop").read_text()
    assert "URL=trash:/" in (desktop / "org.winix.Desktop.Trash.desktop").read_text()
    # Exercise the generated launcher through GLib, with a fake optional Explorer.
    launch = profile / "launched.json"
    env["WINIX_DESKTOP_QA_LAUNCH"] = str(launch)
    env["PATH"] = str(cli.parent) + ":/usr/bin:/bin"
    shim = '#!/usr/bin/python3\nimport json,os,sys\nfrom pathlib import Path\nPath(os.environ["WINIX_DESKTOP_QA_LAUNCH"]).write_text(json.dumps(sys.argv))\n'
    explorer = cli.parent / "winix-explorer"
    explorer.write_text(shim)
    explorer.chmod(0o755)
    subprocess.run(["gio", "launch", str(desktop / "org.winix.Desktop.ThisPC.desktop")], env=env, check=True)
    for _ in range(100):
        if launch.exists():
            break
        time.sleep(.05)
    assert json.loads(launch.read_text())[1:] == ["thispc:/"]
    explorer.unlink()
    fallback = cli.parent / "xdg-open"
    fallback.write_text(shim)
    fallback.chmod(0o755)
    run("--open-this-pc")
    assert json.loads(launch.read_text())[1:] == ["/"]
    settings = cli.parent / "systemsettings"
    settings.write_text(shim)
    settings.chmod(0o755)
    launch.unlink()
    subprocess.run(["gio", "launch", str(desktop / "org.winix.Desktop.Settings.desktop")], env=env, check=True)
    for _ in range(100):
        if launch.exists():
            break
        time.sleep(.05)
    assert json.loads(launch.read_text())[1:] == []
    # Login never recreates deleted/renamed icons, and rollback preserves edits.
    home = desktop / "org.winix.Desktop.Home.desktop"
    home.unlink()
    run("--setup-desktop-icons", "--first-login")
    assert not home.exists()
    settings = desktop / "org.winix.Desktop.Settings.desktop"
    settings.write_text(settings.read_text() + "Comment=User changed this\n")
    run("--remove-desktop-icons")
    assert not layout_request()
    assert entries() == [settings]
    run("--setup-desktop-icons", "--first-login")
    assert entries() == [settings]
    # Explicit setup after removal preserves a conflicting user file/symlink.
    home.symlink_to(settings)
    run("--setup-desktop-icons")
    assert home.is_symlink() and "User changed this" in settings.read_text()
    run("--remove-desktop-icons")
    assert home.is_symlink() and settings.is_file()
    # A disabled XDG desktop must never scatter launchers into the home folder.
    (config / "user-dirs.dirs").write_text('XDG_DESKTOP_DIR="$HOME"\n')
    assert "disabled" in run("--setup-desktop-icons")
    assert not list(profile.glob("org.winix.Desktop.*.desktop"))
    provenance = json.loads((root / "resources/icons/provenance.json").read_text())
    for path in artwork.glob("*.svg"):
        assert hashlib.sha256(path.read_bytes()).hexdigest() == provenance["../desktop-icons/" + path.name]["sha256"]
    # Run the actual local installer twice and remove it, mocking only systemd.
    local = Path(temporary) / "local-install"
    (local / "config").mkdir(parents=True)
    systemctl = cli.parent / "systemctl"
    systemctl.write_text("#!/bin/sh\ncase \"$*\" in *show*) echo loaded;; esac\nexit 0\n")
    systemctl.chmod(0o755)
    local_env = dict(env, HOME=str(local), XDG_CONFIG_HOME=str(local / "config"),
                     XDG_DATA_HOME=str(local / "data"), XDG_STATE_HOME=str(local / "state"))
    build = Path(sys.argv[1]).resolve().parent if len(sys.argv) > 1 else root / "work/build-release"
    install = ["/usr/bin/python3", str(root / "tools/install-local.py"), "--build", str(build)]
    for _ in range(2):
        subprocess.run(install, env=local_env, check=True, stdout=subprocess.PIPE)
        assert len(list((local / "Desktop").glob("*.desktop"))) == 4
    local_cli = local / ".local/bin/winix-desktop"
    def local_selected():
        return json.loads(subprocess.check_output([str(local_cli), "--status"], env=local_env, text=True))["enabled"]
    assert local_selected(), "A new local installation must enable by default"
    assert (local / ".local/bin/winix-desktop-settings").is_file()
    assert (local / ".local/bin/winix-desktop-runtime").is_file()
    subprocess.run([str(local_cli), "--disable"], env=local_env, check=True, stdout=subprocess.PIPE)
    subprocess.run(install, env=local_env, check=True, stdout=subprocess.PIPE)
    assert not local_selected(), "Reinstallation must preserve disabling"
    autostart = local / "config/autostart/org.winix.Desktop.Icons.desktop"
    subprocess.run(["desktop-file-validate", str(autostart)], check=True)
    subprocess.run([*install, "--remove"], env=local_env, check=True, stdout=subprocess.PIPE)
    # Offline setup never contacts systemd, even when every invocation fails.
    systemctl.write_text("#!/bin/sh\nexit 1\n")
    subprocess.run([*install, "--no-restart"], env=local_env, check=True, stdout=subprocess.PIPE)
    assert not local_selected(), "Offline reinstall must retain the disabled profile"
    subprocess.run([*install, "--remove", "--no-restart"], env=local_env, check=True, stdout=subprocess.PIPE)
    assert not list((local / "Desktop").glob("*.desktop"))
    assert not autostart.exists() and not (local / ".local/bin/winix-desktop").exists()
    assert not (local / ".local/bin/winix-desktop-settings").exists()
    assert not (local / "data/winixdesktop/desktop-icons").exists()
print("Desktop icons: install, idempotence, real Exec quoting, optional Explorer, settings, user edits, rollback and artwork passed.")
