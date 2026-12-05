"""Refresh the measured GLB inventory in the modelling handoff."""
from pathlib import Path
import struct,json
root=Path(__file__).resolve().parents[1]
path=root/'Docs'/'建模交付清单.md'
head=path.read_text(encoding='utf-8-sig').split('## 本次 GLB 实测')[0].rstrip()
lines=['## 本次 GLB 实测','','以 GLB 顶点包围盒换算为 UE 的前后深度、左右宽度、高度。数值包含鳍、灯、基座及伸出的部件。','','|源文件|深 × 宽 × 高 cm|三角面|','|---|---:|---:|']
for p in sorted((root/'Art').glob('*.glb')):
    b=p.read_bytes();n=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+n]);a=doc['accessors'][0]
    dims=[(a['max'][i]-a['min'][i])*100 for i in [2,0,1]]
    lines.append('|'+p.name+'|'+' × '.join('%.1f'%d for d in dims)+'|'+format(a['count']//3,',')+'|')
path.write_text(head+'\n\n'+'\n'.join(lines)+'\n',encoding='utf8')

