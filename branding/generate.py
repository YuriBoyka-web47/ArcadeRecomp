# Original Arcade Games Windows resource generator. Python 3 + Pillow.
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import io
root=Path(__file__).resolve().parents[1]
out=root/'branding/icons'
out.mkdir(parents=True,exist_ok=True)
neo=root/'neogeo-launcher'
cps=root/'cps2recomp/assets/icon'
red='#F33340'; silver='#D3E5DC'; jade='#101F19'
def icon(n):
 im=Image.new('RGBA',(512,512))
 d=ImageDraw.Draw(im)
 def p(points,c=red):d.polygon([(x*8,y*8) for x,y in points],fill=c)
 def rect(x,y,w,h,c):d.rectangle((8*x,8*y,8*(x+w)-1,8*(y+h)-1),fill=c)
 d.rounded_rectangle((4,4,507,507),radius=108,fill=jade,outline='#375048',width=8)
 if n==0:
  p([(4,46),(24,17),(32,17),(28,46),(21,46),(22,40),(17,40),(21,34),(23,34),(24,28),(12,46)])
  p([(35,17),(60,17),(55,24),(41,24),(38,39),(47,39),(48,35),(42,35),(43,29),(57,29),(53,46),(30,46)],silver)
 elif n==1:
  p([(9,15),(55,15),(55,43),(49,43),(49,49),(15,49),(15,43),(9,43)],silver)
  rect(16,15,32,22,jade);rect(20,20,24,12,red)
  for x in range(20,47,7):rect(x,41,3,8,jade)
 else:
  for x in (18,30,42):
   rect(x,7,5,50,silver);rect(7,x,50,5,silver)
  rect(13,13,38,38,red);rect(19,19,26,26,jade)
  p([(23,23),(41,23),(41,34),(29,34),(29,37),(41,37),(41,41),(23,41),(23,30),(35,30),(35,27),(23,27)],silver)
 return im
def data(raw):return '\n'.join(','.join(map(str,raw[i:i+32]))+',' for i in range(0,len(raw),32))
preview=Image.new('RGB',(900,290),'#0e1713')
for i,key in enumerate(['ArcadeGames','NeoGeo','CPS2']):
 im=icon(i);im.save(out/(key+'.png'));im.save(out/(key+'.ico'),sizes=[(x,x) for x in (16,20,24,32,40,48,64,96,128,256)])
 sm=im.resize((176,176),Image.Resampling.LANCZOS);preview.paste(sm,(62+i*300,35),sm)
 try:font=ImageFont.truetype('DejaVuSans-Bold.ttf',20)
 except OSError:font=ImageFont.load_default()
 ImageDraw.Draw(preview).text((150+i*300,245),['Arcade Games','Neo Geo','CPS2'][i],fill=silver,font=font,anchor='mm')
 dst=[neo/'packaging/windows/ag-launcher.ico',neo/'packaging/windows/ag-neo.ico',cps/'ag-cps.ico'][i]
 dst.write_bytes((out/(key+'.ico')).read_bytes())
 if i==2:
  buf=io.BytesIO();im.resize((128,128),Image.Resampling.LANCZOS).save(buf,'PNG')
  (cps/'ag_icon_png.h').write_text('#pragma once\n#include <cstddef>\ninline constexpr unsigned char kIconPng[]={\n'+data(buf.getvalue())+'};\ninline constexpr std::size_t kIconPngSize=sizeof(kIconPng);\n')
 else:
  def rgba(x):return im.resize((x,x),Image.Resampling.LANCZOS).tobytes()
  (neo/'src'/('ag_'+key+'.h')).write_text('''#pragma once
#include <SDL.h>
static void agWindowIcon(SDL_Window *w){
 static unsigned char pixels[]={
'''+data(rgba(64))+'''};
 SDL_Surface *s=SDL_CreateRGBSurfaceWithFormatFrom(pixels,64,64,32,256,SDL_PIXELFORMAT_RGBA32);
 if(s){ SDL_SetWindowIcon(w,s); SDL_FreeSurface(s); }
}
''')
preview.save(root/'branding/Preview.png')
