"""Build a portable Windows x64 folder from MinGW-built DSP and a Qt/Assimp prefix.
python portable/package_windows.py BUILD PREFIX DEST [--objdump cross-objdump]
Works on a Linux cross-build host; copies the recursive PE DLL import closure.
"""
import argparse,pathlib,subprocess,re,shutil,json,hashlib
parser=argparse.ArgumentParser();parser.add_argument('build');parser.add_argument('prefix');parser.add_argument('dest');parser.add_argument('--objdump',default='x86_64-w64-mingw32-objdump');a=parser.parse_args()
source=pathlib.Path(__file__).resolve().parents[1];build=pathlib.Path(a.build).resolve();prefix=pathlib.Path(a.prefix).resolve();dest=pathlib.Path(a.dest).resolve();dest.mkdir(parents=True,exist_ok=True)
queue=[];imports={};dlls={p.name.lower():p for p in (prefix/'bin').glob('*.dll')}
for name in ['DSP.exe','dsp-core-tests.exe','dsp-animation-tests.exe','dsp-desktop-tests.exe']:
 target=dest/name;shutil.copy2(build/name,target);queue.append(target)
pluginroot=prefix/'share/qt6/plugins'
for relative in ['platforms/qwindows.dll','imageformats/qjpeg.dll','imageformats/qgif.dll','imageformats/qico.dll']:
 p=pluginroot/relative
 if p.exists():
  target=dest/'plugins'/relative;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,target);queue.append(target)
seen=set();system=set()
while queue:
 binary=queue.pop(0)
 if binary.name.lower()in seen:continue
 seen.add(binary.name.lower())
 data=subprocess.check_output([a.objdump,'-p',str(binary)],text=True)
 names=re.findall(r'DLL Name:\s*(\S+)',data);imports[str(binary.relative_to(dest))]=names
 for name in names:
  if name.lower()in dlls:
   target=dest/dlls[name.lower()].name
   if not target.exists():shutil.copy2(dlls[name.lower()],target)
   queue.append(target)
  else:system.add(name)
(dest/'qt.conf').write_text('[Paths]\nPrefix=.\nPlugins=plugins\n')
for pattern in ['model.DAE','*_p_jackf_*.png']:
 for p in source.glob(pattern):shutil.copy2(p,dest/p.name)
for name in ['rules','catalog','models','animations','licenses','docs']:
 shutil.copytree(source/name,dest/name,dirs_exist_ok=True,ignore=shutil.ignore_patterns('*.blend','*.blend1'))
for name in ['README.md','RELATORIO.md']:
 shutil.copy2(source/name,dest/name)
licenses=prefix/'share/licenses'
if licenses.exists():shutil.copytree(licenses,dest/'licenses/windows-runtime',dirs_exist_ok=True)
(dest/'runtime-manifest-windows.json').write_text(json.dumps({'architecture':'PE32+ x86-64','imports':imports,'systemDLLs':sorted(system),'dlls':{p.name:hashlib.sha256(p.read_bytes()).hexdigest()for p in dest.glob('*.dll')}},indent=2))
print(f'{dest}: DSP.exe and {len(list(dest.glob("*.dll")))} runtime DLLs; {len(imports)} PE files checked')
print('System imports:',', '.join(sorted(system)))
