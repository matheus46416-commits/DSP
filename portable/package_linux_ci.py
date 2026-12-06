"""Bundle a built DSP and its ordinary runtime libraries, retaining host glibc/GPU drivers.
python portable/package_linux.py build/DSP staging/DSP-Linux-x64
Run on the target baseline distro; this does not create a universal Linux ABI.
"""
import pathlib,subprocess,shutil,os,sys,json,re
source=pathlib.Path(__file__).resolve().parents[1];exe=pathlib.Path(sys.argv[1]).resolve();dest=pathlib.Path(sys.argv[2]).resolve();dest.mkdir(parents=True,exist_ok=True)
(dest/'lib').mkdir(exist_ok=True);(dest/'plugins').mkdir(exist_ok=True)
shutil.copy2(exe,dest/'DSP-bin')
for pattern in ['model.DAE','*_p_jackf_*.png']:
 for p in source.glob(pattern):shutil.copy2(p,dest/p.name)
for name in ['rules','catalog','models','licenses','docs','vfx','seal','icons']:shutil.copytree(source/name,dest/name,dirs_exist_ok=True)
shutil.copytree(source/'animations',dest/'animations',ignore=shutil.ignore_patterns('*.blend','*.blend1'),dirs_exist_ok=True)
plugin_dir=pathlib.Path(os.environ.get('DSP_QT_PLUGIN_DIR','/usr/lib/x86_64-linux-gnu/qt6/plugins'))
plugins=[]
for directory,patterns in [('platforms',['libqxcb.so']),('xcbglintegrations',['libqxcb-glx-integration.so','libqxcb-egl-integration.so']),('imageformats',['libqjpeg.so','libqgif.so','libqico.so'])]:
 for pattern in patterns:
  src=plugin_dir/directory/pattern
  if src.exists():
   target=dest/'plugins'/directory/src.name;target.parent.mkdir(exist_ok=True);shutil.copy2(src,target);plugins.append(target)
if not (dest/'plugins/platforms/libqxcb.so').is_file():raise RuntimeError('Missing Qt X11 platform plugin')
excluded=re.compile(r'^(linux-vdso|ld-linux|lib(c|m|dl|pthread|rt|resolv|util)\.so)');libraries={}
for obj in [exe,*plugins]:
 result=subprocess.run(['ldd',str(obj)],capture_output=True,text=True,check=True,env=dict(os.environ,LC_ALL='C'))
 for line in result.stdout.splitlines():
  if 'not found' in line:raise RuntimeError(line)
  m=re.match(r'\s*(\S+) => (/\S+)',line)
  if m and not excluded.match(m[1]):libraries[m[1]]=m[2]
# Keep the host graphics loader and Mesa/DRI stack together on the baseline distro.
# Do not shadow the host's GL dispatch libraries with copies from the build host.
graphics = re.compile(r'^lib(?:GL(?:X|dispatch)?|EGL|OpenGL|GLESv[12]|gbm|drm(?:_[a-z0-9]+)?)\.so')
host_graphics = {name:path for name,path in libraries.items() if graphics.match(name)}
for name in host_graphics: del libraries[name]
for name,path in libraries.items():shutil.copy2(path,dest/'lib'/name)
(dest/'qt.conf').write_text('[Paths]\nPrefix=.\nPlugins=plugins\n')
# Retain runtime package license/copyright notices from the actual build host.
notices=dest/'licenses'/'linux-runtime';notices.mkdir(exist_ok=True);packages=set()
for lib in libraries.values():
 real=pathlib.Path(lib).resolve();result=subprocess.run(['dpkg-query','-S',str(real)],capture_output=True,text=True)
 for line in result.stdout.splitlines():
  package=line.split(': ')[0].split(':')[0]
  if package and '/'not in package:packages.add(package)
for package in packages:
 p=pathlib.Path('/usr/share/doc')/package/'copyright'
 if p.exists():shutil.copy2(p,notices/(package+'.txt'))
launcher='''#!/bin/sh
set -eu
DSP_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
export LD_LIBRARY_PATH="$DSP_ROOT/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$DSP_ROOT/plugins"
export QT_QPA_PLATFORM=xcb
exec "$DSP_ROOT/DSP-bin" "$@"
'''
(dest/'DSP').write_text(launcher);(dest/'DSP').chmod(0o755)
(dest/'runtime-manifest.json').write_text(json.dumps({'libraries':libraries,'host_graphics':host_graphics,'plugins':[str(p.relative_to(dest))for p in plugins],'baseline':'Ubuntu 24.04 x86_64; system glibc, X11 session, OpenGL 3.3 driver and desktop fonts required'},indent=2))
shutil.copy2(source/'tools/benchmark_thor.py',dest/'docs/benchmark_thor.py')
shutil.copy2(source/'docs/benchmark-desempenho.md',dest/'docs/benchmark-desempenho.md')
shutil.copy2(source/'README.md',dest/'README.md')
shutil.copy2(source/'RELATORIO.md',dest/'RELATORIO.md')
print(f'Bundled {len(libraries)} shared libraries and {len(plugins)} plugins in {dest}')
