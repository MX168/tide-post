"""Generate the designated ecology and prop meshes. Existing task IDs resume without resubmission."""
from pathlib import Path
import json,os,time,urllib.request,urllib.error,getpass,sys
root=Path(__file__).resolve().parents[1]/'Art/Tripo';root.mkdir(parents=True,exist_ok=True)
key=os.environ.get('TRIPO_API_KEY') or getpass.getpass('Tripo API key: ')
requests={
'ProofCrab':('Photorealistic abyssal hermit crab adapted to an underwater post office, apple-sized olive rust shell clad in a worn black typewriter ribbon cassette, one antique brass pen-nib pincer and one faded burgundy rubber eraser pincer, anatomically credible segmented legs with barnacles and oxidised bronze rivets. One animal, isolated, no platform, neutral stance, realistic PBR, natural rough shells, no text.',5000),
'Stamp':('A single antique maritime post office hand stamp, upright with a wide circular tarnished brass stamping foot, dark burgundy turned wooden handle, fine wear around grip, salt oxidation and rust on a brass collar, aged red rubber seal on flat bottom. Handheld 18 cm tall functional object, isolated on no base, photorealistic PBR, no writing, no scenery.',2800),
'EchoBell':('One photorealistic deep sea bell jellyfish, naturally semi-opaque pale turquoise gelatinous bell with bioluminescent amber organ and four long trailing off-white perforated paper ribbon tentacles, restrained subaquatic realism, pale cyan subsurface appearance, believable irregular surface and fine radial grooves. Single animal in relaxed pose, isolated, no base.',3500),
'ClockSnail':('Photorealistic small sea snail with fleshy olive foot, two flexible antennae, shell replaced by an antique worn brass nautical pressure gauge, circular oxidised metal case, cloudy glass, faded ivory dial and one dark needle, natural fine sediment and seawater wear, physically plausible shape, single creature, no base. Realistic PBR.',3000),
'PaperRay':('One small realistic underwater manta ray shaped from waterlogged discarded ivory paper sheets and thin brass hinges. Credible manta silhouette, two broad folded wings, thin curved tail, crease relief, saturated paper fibres, worn ink traces and two tiny dark mechanical eyes. Neutral swimming glide pose. Naturalistic material study, no stand, no background.',2800)}
if '--reef' in sys.argv:
    requests={'Cuttlefish':('One isolated photorealistic common cuttlefish Sepia officinalis in neutral horizontal swimming pose, tapered oval mantle on one end, two large lateral eyes and short separated curled arms at the other end, continuous thin undulating fin skirt, subtle dark umber zebra bands on cream striated mantle and silver olive chromatophore skin. Anatomically natural realistic PBR, intact fins, no terrain no stand no text, one whole animal.',3800)}
if '--turtle' in sys.argv:
    requests={'SeaTurtle':('One photorealistic juvenile green sea turtle Chelonia mydas in horizontal swimming rest pose, dorsal shell seen clearly, broad low oval carapace patterned with realistic olive brown scutes, a small rounded head extended in front, four clearly separated natural marine flippers, long paddle shaped foreflippers extended laterally and short rear flippers. Realistic nonmetallic skin, olive mottled back, pale sand belly. Marine wildlife scan for underwater game, whole animal only, no rocks, no coral, no base, no lettering.',4800)}
def api(url,payload=None):
    data=None if payload is None else json.dumps(payload).encode()
    req=urllib.request.Request(url,data,{'Authorization':'Bearer '+key,'Content-Type':'application/json','User-Agent':'TidePostAssetBuild/1.0'})
    try:
        with urllib.request.urlopen(req,timeout=90) as r:o=json.load(r)
    except urllib.error.HTTPError as e:
        try:detail=json.loads(e.read()).get('message','')
        except Exception:detail=''
        raise RuntimeError('HTTP '+str(e.code)+' '+str(detail)[:200]) from None
    if o.get('code',0):raise RuntimeError(str(o.get('code'))+' '+str(o.get('message')))
    return o['data']
manifest=root/('turtle_jobs.json' if '--turtle' in sys.argv else 'reef_jobs.json' if '--reef' in sys.argv else 'jobs.json');jobs=json.loads(manifest.read_text('utf8')) if manifest.exists() else {}
def save():manifest.write_text(json.dumps(jobs,indent=2),encoding='utf8')
for base,version in [('https://openapi.tripo3d.com/v3','v3'),('https://api.tripo3d.com/v2/openapi','v2'),('https://openapi.tripo3d.ai/v3','v3')]:
    try:
        bal=api(base+('/account/balance' if version=='v3' else '/user/balance'));print('Authenticated',version,flush=True);break
    except Exception as e:print('Balance query:',type(e).__name__,str(e)[:160],flush=True)
else:sys.exit('Unable to authenticate with Tripo.')
for name,(prompt,faces) in requests.items():
    if name in jobs:continue
    payload={'prompt':prompt,'face_limit':faces,'texture':True,'pbr':True}
    if version=='v3':payload['model']='P1-20260311';endpoint='/generation/text-to-model'
    else:payload.update(type='text_to_model',model_version='P1-20260311');endpoint='/task'
    try:task=api(base+endpoint,payload)['task_id']
    except Exception as e:
        print(name,'submission:',str(e)[:200],flush=True);break
    jobs[name]={'task_id':task,'version':version,'base':base,'prompt':prompt,'status':'submitted'};save();print(name,task,flush=True)
for name,job in jobs.items():
    dest=root/(name+'.glb')
    if dest.exists() and dest.stat().st_size>1000:continue
    api_base=job['base']+('/tasks/' if job['version']=='v3' else '/task/')
    for _ in range(100):
        status=api(api_base+job['task_id']);state=status['status']
        if state in ('success','failed','cancelled','banned','expired'):
            job['status']=state;job['credits']=status.get('consumed_credit');save()
            if state=='success':
                output=status['output'];url=output.get('model_url') or output.get('pbr_model') or output.get('model')
                if not url or not url.startswith('https://'):raise RuntimeError('Missing model URL')
                with urllib.request.urlopen(url,timeout=150) as r:blob=r.read()
                if blob[:4]!=b'glTF':raise RuntimeError('Downloaded artifact is not GLB')
                temp=dest.with_suffix('.part');temp.write_bytes(blob);temp.replace(dest)
                print(name,'downloaded',len(blob),flush=True)
            else:print(name,state,flush=True)
            break
        time.sleep(8)


