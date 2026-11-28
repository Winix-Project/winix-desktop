#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Record each adapter's real ELF requirements in its native Fedora SDK."""
import argparse
import json
from pathlib import Path
import subprocess


def dependencies(path):
    result = subprocess.check_output(["/usr/lib/rpm/rpmdeps", "--requires", str(path)], text=True)
    return sorted({line for line in result.splitlines() if line and not line.startswith("libwinixdesktop-core.so.")})


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    args = parser.parse_args()
    bundle = args.build.resolve() / "winixdesktop"
    manifest = json.loads((bundle / "bundle.json").read_text())
    for entry in manifest["adapters"]:
        entry["rpm_requires"] = dependencies(bundle / entry["file"])
    (bundle / "bundle.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(json.dumps(manifest, indent=2))
