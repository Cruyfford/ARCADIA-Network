from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageOps
p = Path(__file__).resolve().parents[1]
im = ImageOps.fit(Image.open(p / "assets/hero.bmp"), (512, 512)).convert("RGBA")
layer = Image.new("RGBA", im.size)
d = ImageDraw.Draw(layer)
d.rounded_rectangle((22, 322, 490, 490), radius=28, fill=(6, 20, 34, 186), outline=(167, 224, 247, 220), width=2)
font = p.parent / "ps4/resources/Manrope-Bold.ttf"
d.text((256, 374), "ARCADIA", font=ImageFont.truetype(str(font), 44), anchor="mm", fill="white")
d.text((256, 445), "SHELL LINK", font=ImageFont.truetype(str(font), 27), anchor="mm", fill="white")
Image.alpha_composite(im, layer).convert("RGB").save(p / "sce_sys/icon0.png")
