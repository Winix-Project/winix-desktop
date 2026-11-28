#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Run build/check commands in an isolated distribution filesystem, as Explorer does.

The source is read-only, work/home/run are private, and host D-Bus is unavailable.
Only a filesystem marked for Winix Desktop may be made writable for provisioning.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--root", required=True, type=Path)
parser.add_argument("--work", required=True, type=Path)
parser.add_argument("--overlay", type=Path, help="dedicated Desktop copy-on-write layer over a read-only SDK")
parser.add_argument("--provision", action="store_true")
parser.add_argument("command", nargs=argparse.REMAINDER)
args = parser.parse_args()
root, work = args.root.resolve(), args.work.resolve()
overlay = args.overlay.resolve() if args.overlay else None
source = Path(__file__).resolve().parents[1]
if not (root / "etc/os-release").is_file() or not args.command:
    parser.error("Provide a distribution filesystem and a command.")
if args.provision and not ((overlay or root) / ".winix-desktop-environment.json").is_file():
    parser.error("Provisioning requires a dedicated Winix Desktop environment marker.")
if args.provision and not overlay:
    for name, number, entry in (
        ("passwd", os.getuid(), f"winix-test:x:{os.getuid()}:{os.getgid()}:Winix tests:/home/test:/bin/bash\n"),
        ("group", os.getgid(), f"winix-test:x:{os.getgid()}:\n"),
    ):
        path = root / "etc" / name
        if not any(line.split(":")[2:3] == [str(number)] for line in path.read_text().splitlines()):
            with path.open("a") as output: output.write(entry)
for directory in (work, work / "home", work / "source-work"):
    directory.mkdir(parents=True, exist_ok=True)
uid = "0" if args.provision else str(os.getuid())
gid = "0" if args.provision else str(os.getgid())
command = ["bwrap", "--die-with-parent", "--unshare-user", "--uid", uid, "--gid", gid,
           "--unshare-pid", "--unshare-ipc", "--unshare-uts"]
if overlay:
    if not (overlay / ".winix-desktop-environment.json").is_file():
        parser.error("An overlay requires a dedicated Winix Desktop environment marker.")
    for name in ("upper", "overlay-work"):(overlay / name).mkdir(parents=True, exist_ok=True)
    if args.provision:
        command += ["--overlay-src", str(root), "--overlay", str(overlay / "upper"), str(overlay / "overlay-work"), "/"]
    else:
        # Bubblewrap orders the last source as the uppermost read-only layer.
        command += ["--overlay-src", str(root), "--overlay-src", str(overlay / "upper"), "--ro-overlay", "/"]
else:
    command += ["--bind" if args.provision else "--ro-bind", str(root), "/"]
command += [
           "--bind", str(work), "/work", "--ro-bind", str(source), "/source",
           "--bind", str(work / "source-work"), "/source/work",
           "--bind", str(work / "home"), "/home/test",
           "--proc", "/proc", "--dev", "/dev", "--tmpfs", "/tmp", "--tmpfs", "/run",
           "--ro-bind", str(Path("/etc/resolv.conf").resolve()), "/etc/resolv.conf", "--clearenv"]
environment = {"PATH": "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin",
               "HOME": "/root" if args.provision else "/home/test", "LANG": "C.UTF-8",
               "TZ": "Africa/Tunis", "PYTHONDONTWRITEBYTECODE": "1",
               "DEBIAN_FRONTEND": "noninteractive", "FAKEROOTDONTTRYCHOWN": "1",
               "DBUS_SYSTEM_BUS_ADDRESS": "unix:path=/nonexistent-system-bus"}
for key, value in environment.items(): command += ["--setenv", key, value]
command += ["--chdir", "/source"]
if args.provision:
    fake = work / "fakeroot"
    fake.mkdir(exist_ok=True)
    libraries = list(Path("/usr/lib").glob("**/libfakeroot-sysv.so"))
    if not libraries:
        parser.error("The host needs fakeroot for unprivileged package provisioning.")
    for name, original in {"fakeroot": shutil.which("fakeroot"), "faked": shutil.which("faked-sysv"),
                           "libfakeroot.so": libraries[0]}.items():
        if not original: parser.error("The host needs fakeroot and faked-sysv.")
        shutil.copy2(Path(original).resolve(), fake / name)
    command += ["/work/fakeroot/fakeroot", "-l", "/work/fakeroot/libfakeroot.so", "-f", "/work/fakeroot/faked", "--"]
requested = args.command[1:] if args.command[:1] == ["--"] else args.command
if args.provision and overlay:
    # Identity changes belong inside the merged filesystem, never in its SDK.
    identity = """import os,sys
from pathlib import Path
for name,number,entry in [('passwd',int(sys.argv[1]),sys.argv[3]),('group',int(sys.argv[2]),sys.argv[4])]:
 p=Path('/etc')/name
 if not any(line.split(':')[2:3]==[str(number)] for line in p.read_text().splitlines()):
  with p.open('a') as f:f.write(entry)
os.execvp(sys.argv[5],sys.argv[5:])
"""
    requested = ["python3", "-c", identity, str(os.getuid()), str(os.getgid()),
                 f"winix-test:x:{os.getuid()}:{os.getgid()}:Winix tests:/home/test:/bin/bash\n",
                 f"winix-test:x:{os.getgid()}:\n", *requested]
raise SystemExit(subprocess.call(command + requested))
