"""Real CLI/IPC/persistence/rendering checks. Requires a running X11 DISPLAY.
Usage: python tests/integration.py /absolute/path/to/DSP /path/to/test-artifacts
"""
import subprocess,os,json,sys,pathlib,time,tempfile,struct,math
exe=pathlib.Path(sys.argv[1]).resolve();art=pathlib.Path(sys.argv[2]).resolve();art.mkdir(parents=True,exist_ok=True)
profile=tempfile.TemporaryDirectory(prefix='dsp-integration-');env=dict(os.environ,DSP_DATA_DIR=profile.name,XDG_CACHE_HOME=str(art/'cache'),LIBGL_ALWAYS_SOFTWARE='1');checks=0

def run(*args,ok=True):
 global checks
 r=subprocess.run([str(exe),*map(str,args)],env=env,text=True,capture_output=True,timeout=20)
 checks+=1
 assert (r.returncode==0)==ok,(args,r.returncode,r.stdout,r.stderr)
 return r.stdout if ok else r.stderr
try:
 run('help');run('summon','Pixie',ok=False);run('summon','JackFrost','-2',ok=False);run('summon','JackFrost','2')
 active=json.loads(run('list-active'));assert len(active)==2;ids=[d['id'] for d in active];assert ids[0]!=ids[1]
 lock=pathlib.Path(profile.name)/'daemon.lock';pid=lock.read_text().splitlines()[0]
 run('attack',ids[0]);active=json.loads(run('list-active'));assert active[0]['animation']=='attack' and active[1]['animation']=='idle'
 time.sleep(1.4);assert json.loads(run('list-active'))[0]['animation']=='idle'
 run('move',ids[0],'-999999','999999');active=json.loads(run('list-active'));assert active[0]['x']==-60 and active[0]['y']>=0
 for mode in ['normal','hit','exorcise','celebrate','command','battle','move']:run('mode',mode)
 run('mode','bogus',ok=False);run('hurt','missing',ok=False);run('config','set','limit','1',ok=False)
 run('animate',ids[0],'attack','0',ok=False);run('animate',ids[0],'attack','2');run('idle',ids[0])
 run('favorites','add','JackFrost');assert json.loads(run('favorites'))==['JackFrost'];run('favorites','remove','JackFrost');assert json.loads(run('favorites'))==[]
 run('note','add','Teste com espaços e acentos');assert json.loads(run('notes'))[-1]['text']=='Teste com espaços e acentos'
 run('ask',ok=False);run('timer','nonsense',ok=False);run('timer','1','Timer integration');assert len(json.loads(run('reminders')))==1;time.sleep(1.4);assert json.loads(run('reminders'))==[]
 run('config','set','restore','true');run('config','set','limit','4');run('config','set','frequency','2',ok=False);run('status')
 assert lock.read_text().splitlines()[0]==pid,'more than one renderer'
 run('quit');time.sleep(.5);restored=json.loads(run('list-active'));assert {d['id'] for d in restored}==set(ids)
 run('battle',*ids,'manual',ok=False);run('battle','step','bufu',ok=False)
 run('battle-team',ids[0],'vs',ids[0],ok=False)
 run('battle-team',ids[0],'vs',ids[1])
 for i in range(180):
  time.sleep(1)
  if len(json.loads(run('list-active')))==1:break
 else:raise AssertionError('battle did not end')
 survivor=json.loads(run('list-active'))[0];assert survivor['levelsGained']==1
 time.sleep(2.45);run('exorcise',survivor['id']);time.sleep(1.9);assert json.loads(run('list-active'))==[]
 run('quit');time.sleep(.3)
 # Preserved framebuffer capture and new keyframed animation capture.
 from PIL import Image,ImageChops
 for ms in [0,500,850,1600,2400]:run('--capture-frame',ms,str(art/f'intro-{ms}.png'))
 images={}
 for name,ms in [('attack',600),('hurt',300),('victory',1200),('exorcise',800),('exorcise',1600)]:
  path=art/f'{name}-{ms}.png';run('--capture-animation',name,ms,str(path));images[(name,ms)]=Image.open(path).convert('RGBA')
 idle=Image.open(art/'intro-2400.png').convert('RGBA');assert idle.getchannel('A').getextrema()[1]>0
 assert Image.open(art/'intro-0.png').getchannel('A').getextrema()[1]==0
 for name,ms in [('attack',600),('hurt',300),('victory',1200)]:assert ImageChops.difference(idle,images[(name,ms)]).getbbox() is not None,(name,'unchanged')
 assert images[('exorcise',1600)].getchannel('A').getextrema()[1]==0
 (art/'integration-result.json').write_text(json.dumps({'commandChecks':checks,'result':'passed','platform':'Linux X11 / Xvfb / Mesa software OpenGL','windowsTested':False},indent=2))
 print(f'{checks} CLI checks + IPC lifecycle, restore, battle, and 10 OpenGL captures passed')
finally:
 subprocess.run([str(exe),'quit'],env=env,capture_output=True,timeout=15)
 profile.cleanup()
