#!/usr/bin/python3
"""Install a self-contained user-local development build; no source links."""
import argparse
import os
from pathlib import Path
import runpy
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
home = Path.home()
data = Path(os.environ.get("XDG_DATA_HOME", home / ".local/share"))
config = Path(os.environ.get("XDG_CONFIG_HOME", home / ".config"))
dest = data / "winixdesktop/plugins/plasma/containmentactions/org.winix.desktop.contextmenu.so"
dropin = config / "systemd/user/plasma-plasmashell.service.d/winix-desktop.conf"
envfile = config / "plasma-workspace/env/winix-desktop.sh"
cli = home / ".local/bin/winix-desktop"
settings = cli.with_name("winix-desktop-settings")
runtime = cli.with_name("winix-desktop-runtime")
entry = data / "applications/org.winix.Desktop.desktop"
artwork = data / "winixdesktop/desktop-icons"
autostart = config / "autostart/org.winix.Desktop.Icons.desktop"
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--build", type=Path, default=root / "work/build-release")
parser.add_argument("--remove", action="store_true")
parser.add_argument("--enable", action="store_true")
parser.add_argument("--no-restart", action="store_true", help="install for the next Plasma login without contacting the user service")
args = parser.parse_args()
if args.remove:
    if cli.exists():
        subprocess.run([str(cli), "--disable", "--no-restart"], check=True)
        subprocess.run([str(cli), "--remove-desktop-icons"], check=True)
        if not runpy.run_path(str(cli))["read_icon_state"]().get("files") and artwork.exists():
            shutil.rmtree(artwork)
    for file in [dest,dropin,envfile,cli,settings,runtime,entry,autostart]:
        file.unlink(missing_ok=True)
    if (dest.parent / "winixdesktop").exists():
        shutil.rmtree(dest.parent / "winixdesktop")
else:
    # Replace mapped libraries by rename, never truncate an ELF file in use.
    bundle = args.build / "winixdesktop"
    if not (bundle / "bundle.json").is_file():
        parser.error("Build or assemble the complete Winix Desktop module bundle first.")
    files = sorted(bundle.rglob("*"), key=lambda p: p.name == "bundle.json")
    for source in files:
        target = dest.parent / "winixdesktop" / source.relative_to(bundle)
        if source.is_dir():
            target.mkdir(parents=True, exist_ok=True)
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        temporary = target.with_name(target.name + ".new")
        temporary.unlink(missing_ok=True)
        if source.is_symlink(): temporary.symlink_to(os.readlink(source))
        else: shutil.copy2(source, temporary)
        temporary.replace(target)
    for source, target in [(args.build / "org.winix.desktop.contextmenu.so",dest),
                            (args.build / "winix-desktop-settings",settings),
                            (args.build / "winix-desktop-runtime",runtime),
                            (root / "tools/winix-desktop",cli),
                            (root / "packaging/org.winix.Desktop.desktop",entry)]:
        target.parent.mkdir(parents=True,exist_ok=True)
        temporary = target.with_name(target.name + ".new")
        shutil.copy2(source,temporary)
        temporary.replace(target)
    cli.chmod(0o755)
    artwork.mkdir(parents=True, exist_ok=True)
    for source in (root / "resources/desktop-icons").glob("*.svg"):
        shutil.copy2(source, artwork / source.name)
    autostart.parent.mkdir(parents=True, exist_ok=True)
    # Use the installed absolute command even if ~/.local/bin is not in Plasma's PATH.
    command = "/usr/bin/python3 " + runpy.run_path(str(cli))["desktop_exec"](cli)
    entry.write_text((root / "packaging/org.winix.Desktop.desktop").read_text().replace(
        "Exec=winix-desktop ", "Exec=" + command + " "))
    autostart.write_text((root / "packaging/org.winix.Desktop.Icons.desktop").read_text().replace(
        "Exec=winix-desktop ", "Exec=" + command + " "))
    plugindir = data / "winixdesktop/plugins"
    extra = os.environ.get("QT_PLUGIN_PATH", "")
    search = str(plugindir) + (":" + extra if extra else "")
    dropin.parent.mkdir(parents=True,exist_ok=True)
    dropin.write_text('[Service]\nEnvironment="QT_PLUGIN_PATH=' + search.replace('"','\\"') + '"\n')
    envfile.parent.mkdir(parents=True,exist_ok=True)
    envfile.write_text('#!/bin/sh\nexport QT_PLUGIN_PATH="' + str(plugindir) + '${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"\n')
    envfile.chmod(0o755)
if not args.no_restart:
    subprocess.run(["systemctl","--user","daemon-reload"],check=True)
deferred = ["--no-restart"] if args.no_restart else []
if args.enable and not args.remove:
    subprocess.run([str(cli),"--enable",*deferred],check=True)
elif not args.remove:
    subprocess.run([str(cli),"--initialize",*deferred],check=True)
elif args.remove and not args.no_restart:
    subprocess.run(["systemctl","--user","restart","plasma-plasmashell.service"],check=True)
print("User-local installation removed." if args.remove else "Installed independent user-local files.")
