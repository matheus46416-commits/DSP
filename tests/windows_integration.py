"""Execute the actual Windows PE binaries through Wine on a Linux cross-build host.
This is a Wine compatibility test, not a claim of native Windows validation.
Usage: python tests/windows_integration.py /path/DSP.exe /path/wine64 /path/results
Wine environment (WINEPREFIX, WINEDLLPATH, WINESERVER) must already be configured.
"""
import pathlib,subprocess,os,sys,time,json,tempfile
exe=pathlib.Path(sys.argv[1]).resolve();wine=pathlib.Path(sys.argv[2]).resolve();art=pathlib.Path(sys.argv[3]).resolve();art.mkdir(parents=True,exist_ok=True)
profile=art/'profile';env=dict(os.environ,DSP_DATA_DIR='Z:'+str(profile),LIBGL_ALWAYS_SOFTWARE='1');checks=0;transcript=[]
def run(*args,ok=True):
 global checks
 # Wine can retain host pipe descriptors in a detached child. Capture to
 # regular files so completion is tied to the CLI process, not pipe EOF.
 with tempfile.TemporaryFile(mode='w+',encoding='utf-8') as out,tempfile.TemporaryFile(mode='w+',encoding='utf-8') as errors:
  result=subprocess.run([str(wine),str(exe),*map(str,args)],env=env,text=True,stdout=out,stderr=errors,timeout=55)
  out.seek(0);errors.seek(0);result.stdout=out.read();result.stderr=errors.read()
 checks+=1;transcript.append({'args':list(args),'code':result.returncode,'out':result.stdout,'err':result.stderr})
 assert (result.returncode==0)==ok,(args,result.returncode,result.stdout,result.stderr)
 return result.stdout if ok else result.stderr
try:
 run('--help');run('help');run('summon','missing',ok=False);run('summon','JackFrost','2');active=json.loads(run('list-active'));assert len(active)==2;ids=[d['id']for d in active]
 pid=(profile/'daemon.lock').read_text().splitlines()[0]
 run('attack',ids[0]);state=json.loads(run('list-active'));assert state[0]['animation']=='attack'and state[1]['animation']=='idle'
 time.sleep(1.4);assert json.loads(run('list-active'))[0]['animation']=='idle'
 run('move',ids[0],100,200);assert json.loads(run('list-active'))[0]['x']==100
 for mode in ['normal','hit','exorcise','celebrate','command','battle','move']:run('mode',mode)
 run('mode','invalid',ok=False);run('animate',ids[0],'attack','0',ok=False);run('hurt','invalid',ok=False)
 run('favorites','add','JackFrost');assert json.loads(run('favorites'))==['JackFrost']
 run('note','add','Anotação Windows: João e ações');assert json.loads(run('notes'))[-1]['text']=='Anotação Windows: João e ações'
 # Feed a quoted Windows path through the actual interactive prompt. It should
 # reach the safe document-opening validator without losing its backslashes.
 p=subprocess.run([str(wine),str(exe)],input='open "C:\\Users\\João\\Notas.txt"\n',env=env,text=True,capture_output=True,timeout=20)
 assert p.returncode==0 and 'Escolha um arquivo' in p.stderr,(p.stdout,p.stderr)
 # Exercise random through one DSP prompt, using separate IPC requests for each line.
 p=subprocess.run([str(wine),str(exe)],input='random\nrandom status\nrandom stop\nrandom status\n',
                  env=env,text=True,capture_output=True,timeout=25)
 assert p.returncode==0 and p.stdout.count('Modo random ativo')==2 and p.stdout.count('Modo random desativado')==2,(p.stdout,p.stderr)
 run('ask',ok=False);run('timer','1','Windows timer');time.sleep(1.4);assert json.loads(run('reminders'))==[]
 run('config','set','restore','true');run('status');assert (profile/'daemon.lock').read_text().splitlines()[0]==pid
 run('quit');time.sleep(.4);assert {d['id']for d in json.loads(run('list-active'))}==set(ids)
 run('battle',*ids,'manual',ok=False);run('battle','step','bufu',ok=False)
 run('battle-team',ids[0],'vs',ids[0],ok=False)
 run('battle-team',ids[0],'vs',ids[1])
 for i in range(180):
  time.sleep(1)
  if len(json.loads(run('list-active')))==1:break
 else:raise AssertionError('automatic battle did not finish')
 survivor=json.loads(run('list-active'))[0];assert survivor['levelsGained']==1;time.sleep(2.45);run('exorcise',survivor['id']);time.sleep(1.9);assert json.loads(run('list-active'))==[]
 run('quit');time.sleep(.3)
 for ms in [0,500,850,1600,2400]:run('--capture-frame',ms,'Z:'+str(art/f'intro-{ms}.png'))
 for name,ms in [('attack',600),('hurt',300),('victory',1200),('exorcise',800),('exorcise',1600)]:run('--capture-animation',name,ms,'Z:'+str(art/f'{name}-{ms}.png'))
 from PIL import Image,ImageChops
 idle=Image.open(art/'intro-2400.png').convert('RGBA');assert idle.getchannel('A').getextrema()[1]>0
 assert Image.open(art/'intro-0.png').getchannel('A').getextrema()[1]==0
 assert Image.open(art/'exorcise-1600.png').getchannel('A').getextrema()[1]==0
 for name,ms in [('attack',600),('hurt',300),('victory',1200)]:assert ImageChops.difference(idle,Image.open(art/f'{name}-{ms}.png').convert('RGBA')).getbbox()is not None
 (art/'result.json').write_text(json.dumps({'result':'passed','peCommandChecks':checks,'runtime':'Wine 10.0, Windows x64 PE, Qt qwindows plugin, Mesa OpenGL','nativeWindowsTested':False,'captures':10,'singleRendererPID':True,'unicode':True},indent=2))
 print(f'PASS: {checks} Windows PE command calls; named-pipe IPC, instances, restore, Unicode, timers, battle, and 10 OpenGL captures through Wine')
finally:
 (art/'transcript.json').write_text(json.dumps(transcript,ensure_ascii=False,indent=2))
 subprocess.run([str(wine),str(exe),'quit'],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=55)
 time.sleep(.3)
