from PIL import Image, ImageDraw, ImageFont, ImageFilter
import os
import pathlib
root=str(pathlib.Path(__file__).resolve().parent.parent)
font_path=root+'/tools/fonts/Oswald.ttf'  # Oswald (OFL), estilo GTA
GW,GH=36,42  # alta resolucao, suave sem pixelada
glyphs=[]
for code in range(32,127):
    ch=chr(code)
    ss=4
    im=Image.new('L',(60*ss,60*ss),0)
    d=ImageDraw.Draw(im)
    f=ImageFont.truetype(font_path,43*ss); f.set_variation_by_axes([500])  # Medium
    # baseline com folga p/ gancho do J e descendentes
    d.text((30*ss,36*ss),ch,font=f,fill=255,anchor='ms')
    x0=int((30-GW/2)*ss)
    im=im.crop((x0,0,x0+GW*ss,42*ss)).resize((GW,GH),Image.LANCZOS)
    im=im.point(lambda a:min(255,int(a*1.2))).filter(ImageFilter.MaxFilter(3))  # fino, mas legivel no pequeno
    glyphs.append(bytes(im.getdata()))
# sample
sample=Image.new('RGB',(900,180),(5,8,7)); d=ImageDraw.Draw(sample)
for j,s in enumerate(['JOGAR SOZINHO','LAN (MESMO WI-FI) >','OPCOES 928x520','Um jogo de 1616Arth - feito com Caju']):
    x=20
    for ch in s:
        g=Image.frombytes('L',(GW,GH),glyphs[ord(ch)-32]).resize((GW*2,GH*2),Image.BILINEAR)
        col=(57,231,95) if j==0 else (255,255,255)
        solid=Image.new('RGB',g.size,col); sample.paste(solid,(x,10+j*42),g); x+=42
sample.save('/tmp/font-sample.png')
# logo
logo=Image.open('/home/hatch/workspace/your_files/cidade-livre-xbox360/free-city-logo-capa.png').convert('RGBA')
bbox=logo.getchannel('A').point(lambda a:255 if a>8 else 0).getbbox(); print('logo bbox',bbox,logo.size)
logo=logo.crop(bbox)
LW,LH=288,round(288*logo.height/logo.width)
logo=logo.resize((LW,LH),Image.LANCZOS)
alpha=logo.getchannel('A')
rgb=Image.new('RGB',logo.size,(0,0,0)); rgb.paste(logo,mask=alpha)
q=rgb.quantize(colors=256,method=Image.MEDIANCUT)
pal=q.getpalette()[:768]; idx=bytes(q.getdata()); ab=bytes(alpha.getdata())
preview=Image.new('RGB',(LW,LH),(5,8,7)); preview.paste(logo,mask=alpha); preview.save('/tmp/logo-sample.png')
print('logo',LW,LH,'font bytes',sum(map(len,glyphs)),'idx',len(idx))
def arr(name,data,typ='unsigned char'):
    out=[f'static const {typ} {name}[] = {{']
    for i in range(0,len(data),24): out.append(','.join(str(b) for b in data[i:i+24])+',')
    out.append('};'); return '\n'.join(out)
with open(root+'/src/ui_assets.h','w') as f:
    f.write('// v1.2.26 menu assets. Smooth glyphs baked from Noto Sans\n')
    f.write('// Oswald Medium (estilo GTA, pedido Arthur) (SIL OFL 1.1); logo extraido da capa\n')
    f.write('// do Free City (arte da capa: Balbino), paleta 256 cores.\n')
    f.write('#pragma once\n#include <cstdint>\n')
    f.write(f'static const int UI_GLYPH_W={GW}, UI_GLYPH_H={GH};\n')
    f.write(arr('UI_GLYPH_ALPHA',b''.join(glyphs))+'\n')
    f.write(f'static const int UI_LOGO_W={LW}, UI_LOGO_H={LH};\n')
    f.write(arr('UI_LOGO_PALETTE',bytes(pal))+'\n')
    f.write(arr('UI_LOGO_INDEX',idx)+'\n')
    # alpha 4-bit packed
    packed=bytes(((ab[i]>>4)<<4)|((ab[i+1]>>4) if i+1<len(ab) else 0) for i in range(0,len(ab),2))
    f.write(arr('UI_LOGO_ALPHA4',packed)+'\n')
print('header',os.path.getsize(root+'/src/ui_assets.h'))
