"""Submit and resume the three image-based relics; keep credentials out of the project."""
from pathlib import Path
import getpass,json,os,struct,time,uuid,urllib.request,urllib.error
root=globals().get('art_root',Path(__file__).resolve().parents[1]/'Art/Relics')
names=globals().get('model_names',['WatchLedger','PocketCompass','DispatchBag','WritingDesk'])
face_limit=globals().get('triangle_budget',50000)
key=os.environ.get('TRIPO_API_KEY') or getpass.getpass('Tripo key: ')
base='https://openapi.tripo3d.ai/v3'
def api(endpoint,body=None,ctype='application/json'):
    if isinstance(body,dict):body=json.dumps(body).encode()
    req=urllib.request.Request(base+endpoint,body,{'Authorization':'Bearer '+key,'Content-Type':ctype,'User-Agent':'TidePost/1.1'})
    try:
        with urllib.request.urlopen(req,timeout=75) as f: r=json.load(f)
    except urllib.error.HTTPError as exc:
        print('HTTP',exc.code,exc.read().decode(errors='replace')[:450],flush=True);raise
    if r.get('code',0):raise RuntimeError(str(r.get('message')))
    return r['data']
cache=globals().get('cache_root',root.parents[1]/'Saved/Work')
cache.mkdir(parents=True,exist_ok=True)
manifest=cache/globals().get('manifest_name','relic_tripo_tasks.json')
old=root/'image_jobs.json'
if old.exists() and not manifest.exists():old.replace(manifest)
def read_remote(call):
    for attempt in range(7):
        try:return call()
        except urllib.error.HTTPError as e:
            if e.code<500 and e.code!=429:raise
        except (urllib.error.URLError,TimeoutError,ConnectionError):pass
        time.sleep(min(14,2**attempt))
    raise RuntimeError('Download or query repeatedly interrupted; run again to resume.')
jobs=json.loads(manifest.read_text('utf8')) if manifest.exists() else {}
def save():
    tmp=manifest.with_suffix('.tmp');tmp.write_text(json.dumps(jobs,indent=2),encoding='utf8');tmp.replace(manifest)
read_remote(lambda:api('/account/balance'));print('Authenticated',flush=True)
for name in names:
    j=jobs.setdefault(name,{})
    if 'task_id' in j:continue
    if 'file_token' not in j:
        b=uuid.uuid4().hex;header='--'+b+'\r\nContent-Disposition: form-data; name="file"; filename="'+name+'.png"\r\nContent-Type: image/png\r\n\r\n'
        data=header.encode()+(root/(name+'.png')).read_bytes()+('\r\n--'+b+'--\r\n').encode()
        j.update(api('/files',data,'multipart/form-data; boundary='+b));save()
    args={'model':'v3.1-20260211','file':{'file_token':j['file_token'],'type':'png'},'face_limit':face_limit,'texture':True,'pbr':True,'texture_quality':'detailed'}
    j.update(api('/generation/image-to-model',args));save();print(name,j.get('task_id'),flush=True)
while True:
    pending=False
    for name,j in jobs.items():
        dest=root/(name+'.glb')
        if dest.exists():continue
        s=read_remote(lambda:api('/tasks/'+j['task_id']));j['status']=s['status'];save()
        if s['status']=='success':
            out=s['output'];url=out.get('model_url') or out.get('pbr_model') or out.get('model')
            def download():
                with urllib.request.urlopen(url,timeout=150) as f:return f.read()
            b=read_remote(download)
            assert b[:4]==b'glTF';p=dest.with_suffix('.part');p.write_bytes(b);p.replace(dest)
            print(name,'downloaded',len(b),flush=True)
        elif s['status'] in ('queued','running','pending','processing'):pending=True
        else:raise RuntimeError(name+' '+s['status'])
    if not pending:break
    time.sleep(6)
(root/'provenance.json').write_text(json.dumps({name:{'task_id':j['task_id'],'source':name+'.png','artifact':name+'.glb','model':'v3.1-20260211','requested_faces':face_limit,'texture_quality':'detailed','pbr':True} for name,j in jobs.items()},indent=2),encoding='utf8')
