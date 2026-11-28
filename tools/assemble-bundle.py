#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Assemble one product with a shared core and independently built Plasma adapters."""
import argparse,hashlib,json,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
PLUGIN='org.winix.desktop.contextmenu.so'
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def source_id():
 paths=[ROOT/'CMakeLists.txt',*sorted((ROOT/'src').rglob('*')),*sorted((ROOT/'resources').rglob('*'))]
 h=hashlib.sha256()
 for p in paths:
  if p.is_file():h.update(str(p.relative_to(ROOT)).encode()+b'\0'+p.read_bytes()+b'\0')
 return h.hexdigest()
def rehash(directory,manifest):
 for entry in [manifest['core'],*manifest['adapters']]:
  path=directory/entry['file']
  if not path.resolve().is_relative_to(directory.resolve()):raise ValueError('Module escapes its bundle')
  entry['sha256']=digest(path)
 (directory/'bundle.json').write_text(json.dumps(manifest,indent=2)+'\n')
def merge(directory,extra):
 manifest=json.loads((directory/'bundle.json').read_text());other=json.loads((extra/'bundle.json').read_text())
 for key in ['version','source_id','core_abi']:
  if manifest[key]!=other[key]:raise ValueError('Mismatched bundle '+key)
 for entry in other['adapters']:
  if digest(extra/entry['file'])!=entry['sha256']:raise ValueError('Changed input adapter payload')
  if any(a['plasma_abi']==entry['plasma_abi'] for a in manifest['adapters']):raise ValueError('Duplicate Plasma ABI')
  target=directory/entry['file'];target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(extra/entry['file'],target)
  manifest['adapters'].append(entry)
 manifest['adapters'].sort(key=lambda a:a['plasma_abi'])
 rehash(directory,manifest)
 return manifest
if __name__=='__main__':
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--source-id',action='store_true')
 parser.add_argument('--refresh',type=Path);parser.add_argument('--abi',type=int);parser.add_argument('--plasma');parser.add_argument('--qt');parser.add_argument('--version');parser.add_argument('--built-source');parser.add_argument('--diagnostics',type=int,default=0)
 parser.add_argument('--build',type=Path);parser.add_argument('--output',type=Path);parser.add_argument('--add-bundle',type=Path,action='append',default=[])
 parser.add_argument('--rehash',type=Path)
 args=parser.parse_args()
 if args.source_id:print(source_id())
 elif args.refresh:
  directory=args.refresh/'winixdesktop'
  if args.built_source!=source_id():raise SystemExit('Reconfigure before assembling changed source')
  manifest={'schema':1,'version':args.version,'source_id':args.built_source,'core_abi':1,'core':{'file':'libwinixdesktop-core.so.1'},'adapters':[{'plasma_abi':args.abi,'file':f'adapters/plasma-{args.abi}.so','plasma_build_version':args.plasma,'qt_build_version':args.qt,'diagnostics':bool(args.diagnostics)}]}
  rehash(directory,manifest)
 elif args.rehash:
  rehash(args.rehash,json.loads((args.rehash/'bundle.json').read_text()))
 elif args.build and args.output:
  if args.build.resolve()==args.output.resolve():raise SystemExit('Assembly output must differ from the native build directory')
  args.output.mkdir(parents=True,exist_ok=True)
  for name in [PLUGIN,'winix-desktop-runtime','winix-desktop-settings']:
   shutil.copy2(args.build/name,args.output/name)
  if (args.output/'winixdesktop').exists():shutil.rmtree(args.output/'winixdesktop')
  shutil.copytree(args.build/'winixdesktop',args.output/'winixdesktop',symlinks=True)
  for extra in args.add_bundle:merge(args.output/'winixdesktop',extra)
  print(args.output)
 else:parser.error('Select a refresh, assembly or rehash operation')
