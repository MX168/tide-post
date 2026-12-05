"""Encode three 24 fps Unreal Sequencer captures and export four unobstructed scene photographs."""
from pathlib import Path
import subprocess,sys
from PIL import Image,ImageStat
r=Path(__file__).resolve().parents[1];w=Path(sys.argv[1]);dest=r/'Docs/Cinema';dest.mkdir(exist_ok=True)
for k,name in enumerate(('Opening','Ending_A','Ending_B')):
 folder=w/('Cine%d'%k)/'Saved/FilmFrames'
 assert all((folder/('%04d.png'%n)).is_file() for n in range(360)),name
 for frame in (65,180,290):
  with Image.open(folder/('%04d.png'%frame)) as im:assert max(ImageStat.Stat(im.crop((40,120,1220,490))).stddev[:3])>5,(name,frame)
 titles=[['南栖号失联后，仍有人夜夜守着灯。','分拣舱里，七号邮袋的签收栏还是空的。','潮汐邮局，第 107 位观测者'],['塔灯亮了。','这些信有了去处。','今天的信，送到了。'],['潮水掩住了最后一道光。','打印头吐出一页空白。','有些故事，没能等到。']][k]
 ass=w/'cinema.ass'
 header="[Script Info]\nScriptType: v4.00+\nPlayResX: 1280\nPlayResY: 720\n[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\nStyle: Sub,Microsoft YaHei,29,&H00DCECF3,&H00FFFFFF,&H8028201A,&H80000000,0,0,0,0,100,100,0,0,1,1,1,1,95,70,157,1\n[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
 for i,line in enumerate(titles):
  header+=f'Dialogue: 0,0:00:{i*5:02d}.25,0:00:{(i+1)*5:02d}.00,Sub,,0,0,0,,{{\\fad(470,520)}}{line}\n'
 ass.write_text(header,encoding='utf-8-sig')
 subprocess.run(['ffmpeg' ,'-hide_banner','-loglevel','error','-y','-framerate','24','-i',str(folder/'%04d.png'),'-i',str(r/'Art'/('S_TP_Film%d.wav'%k)),'-frames:v','360','-vf','ass=cinema.ass','-c:v','libx264','-crf','17','-preset','fast','-pix_fmt','yuv420p','-c:a','aac','-b:a','160k','-movflags','+faststart',str(dest/(name+'.mp4'))],check=True,cwd=w)
for fn,k,n in [('01_Wreck',0,63),('02_SortingRoom',0,186),('03_Dawn',1,66),('04_Unsent',2,293)]:
 with Image.open(w/('Cine%d/Saved/FilmFrames/%04d.png'%(k,n))) as im:im.crop((0,92,1280,506)).convert('RGB').save(dest/(fn+'.jpg'),quality=94)
