"""Native preview scene and OFL Manrope type; UI itself is a separate transparent layer."""
from pathlib import Path
import shutil
import struct
from PIL import Image, ImageDraw, ImageFont, ImageOps
base=Path(__file__).resolve().parents[1]
resources=base/"resources"; assets=base/"assets"; sce=base/"sce_sys"; build=base/"build"
for p in (assets,sce,build): p.mkdir(exist_ok=True)
source=Image.open(base.parents[1]/"web"/"assets"/"hero.webp").convert("RGB")
ImageOps.fit(source,(1280,720)).save(assets/"hero.bmp")

# Antialiased RGBA glyph atlas saved as BMP V4 (explicit alpha bitfield, BGRA).
# SDL2 loads this with a true alpha channel instead of a colored chroma key.
CELL_W,CELL_H=64,72
atlas=Image.new("RGBA",(16*CELL_W,12*CELL_H),(255,255,255,0))
d=ImageDraw.Draw(atlas); advances=[]
for style,filename in enumerate(("Manrope-Regular.ttf","Manrope-Bold.ttf")):
    font=ImageFont.truetype(str(resources/filename),48)
    row=[]
    for i in range(95):
        ch=chr(i+32); x=i%16*CELL_W+2; y=(i//16+style*6)*CELL_H
        # Draw from a common ascender origin for a stable baseline.
        d.text((x,y+4),ch,font=font,fill=(255,255,255,255),anchor="la")
        row.append(max(1,round(font.getlength(ch))))
    advances.append(row)
w,h=atlas.size
pixels=atlas.transpose(Image.Transpose.FLIP_TOP_BOTTOM).tobytes("raw","BGRA")
header=struct.pack("<2sIHHI",b"BM",14+108+len(pixels),0,0,14+108)
dib=struct.pack("<IiiHHIIiiII",108,w,h,1,32,3,len(pixels),2835,2835,0,0)
dib+=struct.pack("<IIIII",0x00ff0000,0x0000ff00,0x000000ff,0xff000000,0x73524742)+bytes(48)
assert len(dib)==108
(assets/"font.bmp").write_bytes(header+dib+pixels)
(build/"font_metrics.h").write_text(
 "#ifndef ARCADIA_FONT_METRICS_H\n#define ARCADIA_FONT_METRICS_H\n"
 "#define UI_CELL_W 64\n#define UI_CELL_H 72\n#define UI_FONT_PX 48\n"
 "static const unsigned char ui_advances[2][95] = {\n"+
 ',\n'.join(' {'+','.join(str(v) for v in row)+'}' for row in advances)+
 "\n};\n#endif\n")
shutil.copyfile(resources/"OFL.txt",assets/"font-license.txt")

# Launcher art uses the original ARCADIA scene, not a diamond photo or Sony branding.
icon=ImageOps.fit(source,(512,512),centering=(0.8,0.5)).convert("RGBA")
overlay=Image.new("RGBA",icon.size,(0,0,0,0)); idraw=ImageDraw.Draw(overlay)
for y in range(320,512):idraw.line((0,y,512,y),fill=(2,5,12,min(245,(y-320)*2)))
icon=Image.alpha_composite(icon,overlay);idraw=ImageDraw.Draw(icon)
f=ImageFont.truetype(str(resources/"Manrope-Bold.ttf"),50)
idraw.text((256,434),"ARCADIA",anchor="mm",font=f,fill=(235,246,255,255))
icon.convert("RGB").save(sce/"icon0.png")
