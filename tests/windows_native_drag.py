"""Mouse input through Win32 SendInput on an isolated Wine/X11 desktop, not native Windows."""
import pathlib,subprocess,os,sys,json,tempfile,time
root=pathlib.Path('/workspace/work');exe=pathlib.Path(sys.argv[1]).resolve();wine=root/'win-tools/usr/lib/wine/wine64';helper=pathlib.Path(sys.argv[2]).resolve();output=pathlib.Path(sys.argv[3]).resolve();output.mkdir(parents=True,exist_ok=True)
env=dict(os.environ,DSP_DATA_DIR='Z:'+str(output/'profile'));transcript=[]
(output/'profile').mkdir(exist_ok=True)
(output/'profile/config.json').write_text(json.dumps({'restore':False,'favorites':['JackFrost'],'aiEndpoint':'http://127.0.0.1:12345/retired','aiModel':'retired'}))
def run(binary,*args):
 with tempfile.TemporaryFile(mode='w+',encoding='utf-8')as out,tempfile.TemporaryFile(mode='w+',encoding='utf-8')as error:
  p=subprocess.run([str(wine),str(binary),*map(str,args)],env=env,stdout=out,stderr=error,timeout=55);out.seek(0);error.seek(0);a,b=out.read(),error.read();transcript.append({'binary':binary.name,'args':args,'code':p.returncode,'out':a,'err':b});assert p.returncode==0,(args,p.returncode,a,b);return a
try:
 run(exe,'summon','JackFrost','2');time.sleep(2)
 ids=[d['id']for d in json.loads(run(exe,'list-active'))];assert len(ids)==2
 config=json.loads((output/'profile/config.json').read_text());assert 'aiEndpoint'not in config and 'aiModel'not in config and config['favorites']==['JackFrost']
 for mode in ['normal','hit','exorcise','celebrate','command','battle','move']:
  for id,x in zip(ids,[50,650]):run(exe,'move',id,str(x),'450')
  run(exe,'mode',mode);run(helper)
  active={d['id']:d for d in json.loads(run(exe,'list-active'))};assert set(active)==set(ids)
  assert active[ids[0]]['x']==130 and active[ids[0]]['y']==394,active
  assert active[ids[1]]['x']==730 and active[ids[1]]['y']==394,active
 (output/'result.json').write_text(json.dumps({'result':'passed','runtime':'Windows PE via Wine 10.0; Win32 SendInput mouse events','modes':7,'nativeMouseDrags':14,'configurationCleanup':True,'nativeWindowsTested':False},indent=2));print('PASS: 14 Win32 SendInput drags across all 7 modes, two independent instances, no exorcism/click actions; retired settings purged')
finally:
 run(exe,'quit');time.sleep(.3);(output/'transcript.json').write_text(json.dumps(transcript,ensure_ascii=False,indent=2))
