"""Copy referenced environment packages from the supplied Content directory into this project."""
from pathlib import Path
import gzip,json,re,shutil,sys
root=Path(__file__).resolve().parents[1]; source=Path(sys.argv[1])
paths={('/Game/'+p.relative_to(source).with_suffix('').as_posix()).lower():p for p in source.rglob('*.uasset')}
names={p.stem:p for p in paths.values()}
items,_=json.loads(gzip.decompress((root/'Art/ShipLayout.json.gz').read_bytes()))
extra='MI_Caustics SM_Ground SM_Rock01 SM_Rock02 SM_Rock03 SM_Rock04 SM_Coral_Elkhorn SM_Coral_Finger SM_Coral_Pocillopora SM_Coral_Tube SM_Starfish SM_BarnacleCluster01 SM_Bottle02 SM_Telescope01 SM_Lantern01 SM_Crate SM_Barrel SM_Anchor SM_WoodPlank01 SM_Fish01 SM_Fish02'.split()
selected={i[0] for i in items}|set(extra)
queue=[names[n] for n in selected]; done=set()
while queue:
    p=queue.pop()
    if p in done:continue
    done.add(p)
    blob=p.read_bytes()
    for match in re.findall(rb'/Game/UnderwaterShip/[A-Za-z0-9_/]+',blob,re.I):
        ref=paths.get(match.decode().lower())
        if ref and ref not in done:queue.append(ref)
    dst=root/'Content'/p.relative_to(source);dst.parent.mkdir(parents=True,exist_ok=True)
    if not dst.exists():shutil.copy2(p,dst)
lookup={n:'/Game/'+names[n].relative_to(source).with_suffix('').as_posix() for n in sorted(selected)}
(root/'Art/EnvironmentPaths.json').write_text(json.dumps(lookup,indent=2),encoding='utf8')
print('Migrated',len(done),'packages',sum(p.stat().st_size for p in done)//1048576,'MiB')


