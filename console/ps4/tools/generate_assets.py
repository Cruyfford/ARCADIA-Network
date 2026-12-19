"""Generate PS4 package resources from the original, approved Arcadia artwork."""
from pathlib import Path
import shutil
from PIL import Image, ImageDraw, ImageFont, ImageOps
base = Path(__file__).resolve().parents[1]
repo = base.parents[1]
assets = base / "assets"
sce = base / "sce_sys"
assets.mkdir(exist_ok=True)
sce.mkdir(exist_ok=True)
source = Image.open(repo / "web/assets/hero.webp").convert("RGB")
ImageOps.fit(source, (1280,720)).save(assets/"hero.bmp")
fontpath=Path("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf")
font=ImageFont.truetype(str(fontpath),30)
atlas=Image.new("RGB",(640,288),(255,0,255))
d=ImageDraw.Draw(atlas)
for i in range(95):
    d.text(((i%16)*40+1,(i//16)*48+4),chr(i+32),font=font,fill="white")
atlas.save(assets/"font.bmp")
shutil.copyfile("/usr/share/doc/fonts-dejavu-core/copyright",assets/"font-license.txt")
icon=ImageOps.fit(source,(512,512))
shade=Image.new("RGBA",icon.size,(0,0,0,90))
icon=Image.alpha_composite(icon.convert("RGBA"),shade)
d=ImageDraw.Draw(icon)
f=ImageFont.truetype(str(fontpath),55)
d.text((256,400),"ARCADIA",anchor="mm",font=f,fill="white")
icon.convert("RGB").save(sce/"icon0.png")
