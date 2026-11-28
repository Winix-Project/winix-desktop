#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Assemble one RPM with a baseline common core and native Plasma ABI adapters."""
import argparse
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
from datetime import datetime
from zoneinfo import ZoneInfo

root = Path(__file__).resolve().parents[2]
import sys
sys.path.insert(0, str(root / "tools"))
from product_metadata import product_metadata, debian_description, maintainer, rpm_description
product = product_metadata()
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("build", type=Path)
parser.add_argument("--adapter-bundle", action="append", type=Path, default=[])
parser.add_argument("--require-abi", action="append", type=int, help="required library ABI; defaults to the Fedora 41–45 matrix: 6, 7, 8")
parser.add_argument("--release", default="0.1.beta", help="product package revision, without a Fedora release suffix")
args = parser.parse_args()
os.umask(0o022)
build = args.build.resolve()
cache = (build / "CMakeCache.txt").read_text()
version = re.search(r"^CMAKE_PROJECT_VERSION:STATIC=(.+)$", cache, re.MULTILINE)[1]
source_version = re.search(r"project\(WinixDesktop VERSION ([0-9.]+)", (root / "CMakeLists.txt").read_text())[1]
if version != source_version or not re.fullmatch(r"[0-9]+(?:[.][0-9]+[.]beta)?", args.release):
    raise SystemExit("Reconfigure the current product source and use a numeric package revision.")
if "WINIX_DESKTOP_ENABLE_DIAGNOSTICS:BOOL=ON" in cache:
    raise SystemExit("Release RPMs require diagnostics OFF.")

def module(name, file):
    spec = importlib.util.spec_from_file_location(name, root / file)
    result = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(result)
    return result

assembly = module("bundle_assembly", "tools/assemble-bundle.py")
dependency_tool = module("rpm_dependencies", "tools/rpm-module-dependencies.py")
stage = build / "rpm-stage"
if stage.exists():
    shutil.rmtree(stage)
subprocess.run(["cmake", "--install", str(build), "--prefix", "/usr"], env=dict(os.environ, DESTDIR=str(stage)), check=True)
plugins = list(stage.rglob("org.winix.desktop.contextmenu.so"))
if len(plugins) != 1:
    raise SystemExit("Expected exactly one public plugin entry point.")
plugin = plugins[0]
bundle = plugin.parent / "winixdesktop"
manifest = json.loads((bundle / "bundle.json").read_text())
if manifest["source_id"] != assembly.source_id():
    raise SystemExit("Rebuild the current product source before packaging.")
for entry in manifest["adapters"]:
    entry["rpm_requires"] = dependency_tool.dependencies(bundle / entry["file"])
assembly.rehash(bundle, manifest)
for extra in args.adapter_bundle:
    manifest = assembly.merge(bundle, extra.resolve())
required_abis = set(args.require_abi or [6, 7, 8])
if not required_abis.issubset({entry["plasma_abi"] for entry in manifest["adapters"]}):
    raise SystemExit("The unified Fedora release is missing required native Plasma ABI adapters: " + str(sorted(required_abis)))
if any(entry.get("diagnostics") or not entry.get("rpm_requires") for entry in manifest["adapters"]):
    raise SystemExit("Every adapter must have diagnostics OFF and native SDK RPM requirements.")

for path in [stage,*stage.rglob("*")]:
    if path.is_symlink():continue
    path.chmod(0o755 if path.is_dir() or path.stat().st_mode & 0o111 else 0o644)

libdir = subprocess.check_output(["rpm", "--eval", "%{_libdir}"], text=True).strip()
arch = subprocess.check_output(["rpm", "--eval", "%{_arch}"], text=True).strip()
plugin_dir = libdir + "/qt6/plugins/plasma/containmentactions"
if plugin.parent != stage / plugin_dir.lstrip("/"):
    raise SystemExit("Configure the baseline SDK with Fedora's native Qt plugin installation path.")

# Common files retain RPM's normal automatic dependency generation. Only the
# private adapters are excluded: their complete ELF requirements are conditional
# on their actual Plasma SONAME, so an inactive module cannot raise Qt's floor.
native_requirements = set()
families = []
for entry in manifest["adapters"]:
    abi = entry["plasma_abi"]
    matching = [requirement for requirement in entry["rpm_requires"] if requirement.startswith(f"libPlasma.so.{abi}()")]
    if len(matching) != 1:
        raise SystemExit("The recorded adapter requirements disagree with its native Plasma ABI.")
    family = matching[0]
    families.append(family)
    for requirement in entry["rpm_requires"]:
        if "\n" in requirement:
            raise SystemExit("Malformed native RPM requirement.")
        if requirement != family:
            native_requirements.add(f"({requirement} if {family})")
requires = ["plasma-desktop >= 6.3", "plasma-workspace >= 6.3", "qt6-qtsvg", "xdg-utils", "/usr/bin/systemsettings",
            "/usr/bin/kreadconfig6", "/usr/bin/kwriteconfig6", "/usr/bin/systemctl",
            "(" + " or ".join(families) + ")", *sorted(native_requirements)]

top = build / "rpmbuild"
for name in ["BUILD", "BUILDROOT", "RPMS", "SOURCES", "SPECS", "SRPMS", "TMP"]:
    (top / name).mkdir(parents=True, exist_ok=True)
spec_path = top / "SPECS/winix-desktop.spec"
spec_path.write_text("""# Generated by packaging/rpm/build-package.py.
# SPDX-License-Identifier: GPL-2.0-or-later
%global debug_package %{nil}
%global _build_id_links none
%global __provides_exclude_from ^%{_libdir}/qt6/plugins/plasma/containmentactions/winixdesktop/.*$
%global __requires_exclude_from ^%{_libdir}/qt6/plugins/plasma/containmentactions/winixdesktop/adapters/.*[.]so$
# The core is private to this package and resolved through its local RUNPATH.
%global __requires_exclude ^libwinixdesktop-core[.]so[.].*$
Name: winix-desktop
Version: """ + version + "\nRelease: " + args.release + "\nExclusiveArch: " + arch + """
Summary: @SUMMARY@
Packager: @PACKAGER@
Vendor: @VENDOR@
URL: @HOMEPAGE@
BugURL: @BUGURL@
License: GPL-2.0-or-later AND GPL-3.0-or-later AND GPL-3.0-only AND LGPL-3.0-or-later
""" + "".join("Requires: " + requirement + "\n" for requirement in requires) + """
%description
@DESCRIPTION@

%prep
%build
%install
mkdir -p %{buildroot}
cp -a """ + str(stage) + "/. %{buildroot}/\n" + """
%check
# Standard Fedora post-install processing has completed. Bind the manifest to
# the final stripped payload, preserving normal RPM policy and file metadata.
python3 """ + str(root / "tools/assemble-bundle.py") + " --rehash %{buildroot}" + plugin_dir + "/winixdesktop\n" + """
%files
%{_bindir}/winix-desktop
%{_bindir}/winix-desktop-runtime
%{_bindir}/winix-desktop-settings
%{_libdir}/qt6/plugins/plasma/containmentactions/org.winix.desktop.contextmenu.so
%{_libdir}/qt6/plugins/plasma/containmentactions/winixdesktop/
%{_datadir}/metainfo/org.winix.Desktop.metainfo.xml
%{_datadir}/applications/org.winix.Desktop.desktop
%{_datadir}/winixdesktop/
%doc %{_datadir}/doc/winix-desktop/
%config(noreplace) %{_sysconfdir}/xdg/autostart/org.winix.Desktop.Icons.desktop
%changelog
""" + "* " + datetime.fromtimestamp((root / "CMakeLists.txt").stat().st_mtime, ZoneInfo("Africa/Tunis")).strftime("%a %b %d %Y") +
    " JokanderX <abrt2551@gmail.com> - " + version + "-" + args.release + "\n- Unified package with native Plasma ABI adapters.\n")
spec_text = spec_path.read_text()
for key, value in {"SUMMARY": product["summary"], "DESCRIPTION": rpm_description(product),
                   "PACKAGER": maintainer(product), "VENDOR": product["developer"],
                   "HOMEPAGE": product["urls"]["homepage"], "BUGURL": product["urls"]["bugtracker"]}.items():
    spec_text = spec_text.replace("@"+key+"@", value.replace("%", "%%"))
spec_path.write_text(spec_text)
subprocess.run(["rpmbuild", "-bb", "--define", "_topdir " + str(top), "--define", "_tmppath " + str(top / "TMP"), str(spec_path)], check=True)
candidate = top / "RPMS" / arch / f"winix-desktop-{version}-{args.release}.{arch}.rpm"
out = root / "work/packages"
out.mkdir(parents=True, exist_ok=True)
shutil.copy2(candidate, out / candidate.name)
print(out / candidate.name)
