#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Record a Plasma adapter's native Debian dependencies in its own SDK."""
import argparse,json,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def dependencies(files,core_directory):
 with tempfile.TemporaryDirectory(prefix='winixdesktop-shlibs-') as temporary:
  work=Path(temporary);(work/'debian').mkdir()
  (work/'debian/control').write_bytes((ROOT/'packaging/debian/control').read_bytes())
  (work/'debian/shlibs.local').write_text('libwinixdesktop-core 1 winix-desktop\n')
  output=subprocess.check_output(['dpkg-shlibdeps','-O','-xwinix-desktop','-l'+str(core_directory),*map(str,files)],cwd=work,text=True)
  return output.strip().removeprefix('shlibs:Depends=')
if __name__=='__main__':
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('build',type=Path);args=parser.parse_args()
 directory=args.build.resolve()/'winixdesktop';manifest=json.loads((directory/'bundle.json').read_text())
 for entry in manifest['adapters']:
  entry['debian_dependencies']=dependencies([directory/entry['file']],directory)
 (directory/'bundle.json').write_text(json.dumps(manifest,indent=2)+'\n')
 print(json.dumps(manifest,indent=2))
