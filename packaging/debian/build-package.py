#!/usr/bin/python3
"""Build a self-contained binary .deb from the configured CMake build."""
import argparse
import gzip
from datetime import datetime
from email.utils import format_datetime
from zoneinfo import ZoneInfo
import os
from pathlib import Path
import shutil
import subprocess
import re
import hashlib
import json
import importlib.util

root=Path(__file__).resolve().parents[2]
import sys
sys.path.insert(0, str(root / "tools"))
from product_metadata import product_metadata, debian_description, maintainer
product = product_metadata()
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("build",nargs="?",type=Path,default=root/"work/build-release")
parser.add_argument("--adapter-bundle",action="append",type=Path,default=[],help="native SDK bundle providing another Plasma ABI")
args=parser.parse_args()
os.umask(0o022)
build=args.build.resolve()
cache=(build/"CMakeCache.txt").read_text()
version=re.search(r"^CMAKE_PROJECT_VERSION:STATIC=(.+)$",cache,re.MULTILINE).group(1)
source_version=re.search(r"project\(WinixDesktop VERSION ([0-9.]+)", (root/"CMakeLists.txt").read_text()).group(1)
if version != source_version:
    raise SystemExit("Reconfigure the build directory for the current source version before packaging.")
if "WINIX_DESKTOP_ENABLE_DIAGNOSTICS:BOOL=ON" in cache:
    raise SystemExit("Release packages require WINIX_DESKTOP_ENABLE_DIAGNOSTICS=OFF.")
stage=build/"package-stage"
if stage.exists():shutil.rmtree(stage)
env=dict(os.environ,DESTDIR=str(stage))
subprocess.run(["cmake","--install",str(build),"--prefix","/usr","--strip"],env=env,check=True)
(stage/"DEBIAN").mkdir()
plugin=next(stage.glob("usr/lib/*/qt6/plugins/plasma/containmentactions/*.so"))
bundle=plugin.parent/"winixdesktop"
spec=importlib.util.spec_from_file_location("assemble_bundle",root/"tools/assemble-bundle.py")
assembly=importlib.util.module_from_spec(spec);spec.loader.exec_module(assembly)
manifest=json.loads((bundle/"bundle.json").read_text())
if manifest["source_id"]!=assembly.source_id():raise SystemExit("Rebuild the current source before packaging.")
spec=importlib.util.spec_from_file_location("module_dependencies",root/"tools/debian-module-dependencies.py")
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
for entry in manifest["adapters"]:
    entry["debian_dependencies"]=module.dependencies([bundle/entry["file"]],bundle)
assembly.rehash(bundle,manifest)
for extra in args.adapter_bundle:
    manifest=assembly.merge(bundle,extra.resolve())
if {a["plasma_abi"] for a in manifest["adapters"]}!={6,7}:
    raise SystemExit("The universal release requires verified adapters for Plasma library ABIs 6 and 7.")
if any(a.get("diagnostics") for a in manifest["adapters"]):
    raise SystemExit("Every release adapter must have diagnostics OFF.")
for entry in manifest["adapters"]:
    if not entry.get("debian_dependencies"):raise SystemExit("Collect each adapter's dependencies in its native SDK first.")
    subprocess.run(["strip","--strip-unneeded",str(bundle/entry["file"])],check=True)
assembly.rehash(bundle,manifest)
common=module.dependencies([plugin,stage/"usr/bin/winix-desktop-settings",stage/"usr/bin/winix-desktop-runtime",bundle/manifest["core"]["file"]],bundle)
# Common code is built against the baseline. Inactive adapters do not impose
# newer Qt/KF requirements on old systems; their matched native Plasma workspace
# supplies that generation's Qt/KF dependencies. Keep the lowest declared minimum
# for names shared across generations, and OR the alternative Plasma SONAMEs.
groups={}
common_names={d.split(" ",1)[0] for d in common.split(", ")}
for text in [common,*[a["debian_dependencies"] for a in manifest["adapters"]]]:
    for dependency in text.split(", "):
        name=dependency.split(" ",1)[0]
        if "|" in dependency:raise SystemExit("Review an unexpected alternative dependency: "+dependency)
        if name not in groups:groups[name]=dependency;continue
        if name in common_names:continue
        previous=re.search(r"\(>= ([^)]+)\)",groups[name]);current=re.search(r"\(>= ([^)]+)\)",dependency)
        if not current:groups[name]=name
        elif previous and subprocess.run(["dpkg","--compare-versions",current[1],"lt",previous[1]]).returncode==0:groups[name]=dependency
for family in ["libplasma","libplasmaquick"]:
    alternatives=[groups.pop(family+str(abi)) for abi in [6,7]]
    groups[family]=" | ".join(alternatives)
dependencies=", ".join(groups[name] for name in sorted(groups))
architecture=subprocess.check_output(["dpkg","--print-architecture"],text=True).strip()
control=stage/"DEBIAN"
control.mkdir(exist_ok=True)
(control/"conffiles").write_text("/etc/xdg/autostart/org.winix.Desktop.Icons.desktop\n")
(control/"control").write_text("Package: winix-desktop\nVersion: "+product["debian_version"]+"\nArchitecture: "+architecture+
    "\nMaintainer: "+maintainer(product)+"\nHomepage: "+product["urls"]["homepage"]+"\nSection: kde\nPriority: optional\nDepends: "+dependencies+
    ", plasma-desktop (>= 4:6.3), plasma-workspace (>= 4:6.3), libqt6svg6, qt6-svg-plugins, python3, libkf6config-bin, xdg-utils, systemsettings\n"+
    "Description: "+debian_description(product))
doc=stage/"usr/share/doc/winix-desktop"
# Retain every original component notice, with an index at Debian's standard path.
notice_paths=["provenance.md","artwork/AUTHORS.Win11"]
copyright_text="Winix Desktop\nWinix-owned copyright: 2026 JokanderX <abrt2551@gmail.com>\nSource: "+product["urls"]["vcs-browser"]+"\n\nOriginal component authorship and provenance follow unchanged. Full license texts remain installed with the component notices.\nThe combined plugin retains its GPL-3.0 artwork terms; component notices take precedence.\nOn Debian systems, the complete GPL version 2, GPL version 3 and LGPL version 3\ntexts are in /usr/share/common-licenses/GPL-2, /usr/share/common-licenses/GPL-3\nand /usr/share/common-licenses/LGPL-3 respectively. The installed LICENSE,\nartwork/COPYING.GPL-3.0 and licenses/LGPL-3.0 copies remain unchanged.\n\n"
for name in notice_paths:
    path=doc/name
    if not path.is_file():raise SystemExit("Missing component license/provenance: "+name)
    copyright_text+="===== "+name+" =====\n"+path.read_text()+"\n\n"
(doc/"copyright").write_text(copyright_text)
released=datetime.fromisoformat(product["date"]).replace(tzinfo=ZoneInfo("Africa/Tunis"))
changelog="winix-desktop ("+product["debian_version"]+") unstable; urgency=medium\n\n  * First public 0.1.0 Beta with unified product metadata\n    and native Plasma adapters.\n  * Preserve component notices, user configuration\n    and the release diagnostics policy.\n\n -- "+maintainer(product)+"  "+format_datetime(released)+"\n"
(doc/"changelog.gz").write_bytes(gzip.compress(changelog.encode(),mtime=0))
size=sum(p.stat().st_size for p in (stage/"usr").rglob("*") if p.is_file() and not p.is_symlink())
with (control/"control").open("a") as file:file.write("Installed-Size: "+str((size+1023)//1024)+"\n")
checksums=[]
for path in sorted(stage.rglob("*")):
    relative=path.relative_to(stage).as_posix()
    if path.is_file() and not path.is_symlink() and not relative.startswith("DEBIAN/") and relative != "etc/xdg/autostart/org.winix.Desktop.Icons.desktop":
        checksums.append(hashlib.md5(path.read_bytes(),usedforsecurity=False).hexdigest()+"  "+relative)
(control/"md5sums").write_text("\n".join(checksums)+"\n")
out=root/"work/packages"
out.mkdir(parents=True,exist_ok=True)
target=out/("winix-desktop_"+product["debian_version"]+"_"+architecture+".deb")
for path in [stage,*stage.rglob("*")]:
    if path.is_symlink():continue
    path.chmod(0o755 if path.is_dir() or path.stat().st_mode & 0o111 else 0o644)
subprocess.run(["dpkg-deb","--root-owner-group","--build",str(stage),str(target)],check=True)
print(target)
