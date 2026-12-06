"""Extract confirmed DSP effect crops. Requires Pillow (development only)."""
import argparse
import io
import json
from pathlib import Path
import zipfile
from PIL import Image

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("archive", type=Path)
parser.add_argument("bears", nargs="?", type=Path)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
output = root / "vfx/sprites"
output.mkdir(parents=True, exist_ok=True)
manifest = {}
with zipfile.ZipFile(args.archive) as archive:
    def extract(key, suffix, boxes=None, scale=1, smooth=False, local=None):
        if local:
            image = Image.open(local).convert("RGBA")
            source = str(local.relative_to(root)) if local.is_relative_to(root) else local.name
        else:
            matches = [n for n in archive.namelist() if n.endswith(suffix)]
            if len(matches) != 1:
                raise ValueError((suffix, matches))
            source = matches[0]
            image = Image.open(io.BytesIO(archive.read(source))).convert("RGBA")
        frames = []
        for i, (x, y, w, h) in enumerate(boxes or [(0, 0, *image.size)]):
            if x < 0 or y < 0 or x + w > image.width or y + h > image.height:
                raise ValueError((key, i, image.size, (x,y,w,h)))
            name = f"{key}-{i:02}.png"
            frame = image.crop((x,y,x+w,y+h))
            if key == "smoke":
                frame.putdata([(0,0,0,0) if pixel == (255,255,255,255) else pixel
                               for pixel in frame.get_flattened_data()])
            frame.save(output / name)
            frames.append({"file": "vfx/sprites/" + name, "crop": [x,y,w,h]})
        manifest[key] = dict(source=source, frames=frames, scale=scale,
                             filter="smooth" if smooth else "nearest")

    extract("note", "/particle/particles.png", [(0,32,8,8)], 2)
    extract("snowflake", "/particle/particles.png", [(x,0,8,8) for x in range(0,64,8)], 2)
    extract("soul", "/minecraftParticles.png", [(79,0,13,13)],2)
    extract("smoke", "/minecraftParticles2.png", [(160,y,16,15) for y in (96,112,128,144)],2)
    extract("tear", "/items/ghast_tear.png", scale=2)
    extract("fireball", "/items/fireball.png", scale=2)
    extract("sweat", " - Overworld Emotions.png", [(64,64,32,32)])
    for variant in ("lavanda", "rosa", "escuro"):
        name = f"ursinho_fantasma_{variant}.png"
        local = args.bears / name if args.bears else None
        for phase, y in [("float", 0), ("fade", 20)]:
            extract(f"bear-{variant}-{phase}", "/" + name,
                    [(x,y,16,20) for x in range(0,96,16)], 2, local=local)
    for key, number in [("flash",26), ("star",27), ("big-star",16)]:
        extract(key, f"/BTLEFF.BIN_{number}.png")
    for key, row in [("fire",0), ("ice",1), ("psychic",5), ("barrier",20)]:
        extract(key,"",[(x,row*128,128,128) for x in range(0,1024,128)], smooth=True,
                local=root/"vfx/smt_inspired_vfx_spritesheet.png")
(root / "vfx/vfx_manifest.json").write_text(json.dumps(manifest,indent=2) + "\n")
