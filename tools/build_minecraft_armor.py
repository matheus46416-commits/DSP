"""Build equipment model variants from the bundled armor atlases."""
from copy import deepcopy
import json
from pathlib import Path
from shutil import copyfile
from zipfile import ZipFile
import xml.etree.ElementTree as ET

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
NS = "{http://www.collada.org/2005/11/COLLADASchema}"
ET.register_namespace("", NS[1:-1])
SLOTS = {"helmet": ("head",), "chestplate": ("body", "rightArm", "leftArm"),
         "leggings": ("rightLeg", "leftLeg"), "boots": ("rightLeg", "leftLeg")}
LEFT_UV = {"leftArm": (32, 48, 40, 16), "leftLeg": (16, 48, 0, 16)}


def remap_ids(element, old, new):
    for item in element.iter():
        for key, value in list(item.attrib.items()):
            if value == old or value.startswith(old + "-"):
                item.set(key, new + value[len(old):])
            elif value == "#" + old or value.startswith("#" + old + "-"):
                item.set(key, "#" + new + value[len(old) + 1:])


def add_piece(root, slot, part, material):
    original = part + "_001-mesh"
    name = slot + "_" + original
    library = root.find(NS + "library_geometries")
    mesh = deepcopy(library.find(f"{NS}geometry[@id='{original}']"))
    remap_ids(mesh, original, name)
    mesh.set("name", name)
    mesh.find(".//" + NS + "triangles").set("material", material)
    for source in mesh.findall(".//" + NS + "float_array"):
        key = source.get("id")
        values = list(map(float, source.text.split()))
        if "-positions-" in key:
            points = [values[i:i+3] for i in range(0, len(values), 3)]
            center = [(min(p[i] for p in points) + max(p[i] for p in points)) / 2 for i in range(3)]
            for point in points:
                if slot == "boots":
                    point[1] = center[1] - (center[1] - point[1]) * .42 - .2175
                point[:]=[v + (.024 if v >= c else -.024) for v,c in zip(point,center)]
            values = [v for point in points for v in point]
        elif "-map-" in key:
            for i in range(0, len(values), 2):
                u, v = values[i]*64, (1-values[i+1])*64
                if part in LEFT_UV:
                    x,y,tx,ty = LEFT_UV[part]
                    u,v = tx+u-x,ty+v-y
                values[i:i+2] = u/64, 1-v/32
        else:
            continue
        source.text = " ".join(map(str, values))
    library.append(mesh)
    for node in root.iter(NS + "node"):
        instance = node.find(f"{NS}instance_geometry[@url='#{original}']")
        if instance is None:
            continue
        piece = deepcopy(instance)
        piece.set("url", "#" + name)
        piece.set("name", name)
        piece.find(".//" + NS + "instance_material").set("target", "#" + material)
        piece.find(".//" + NS + "instance_material").set("symbol", material)
        attachment = ET.SubElement(node, NS + "node", {"id": name + "_node", "name": name + "_node", "type": "NODE"})
        attachment.append(piece)
        return
    raise ValueError(original)


def add_material(root, name, texture):
    images = root.find(NS + "library_images")
    image = deepcopy(images[0])
    image.set("id", name + "_image")
    image.set("name", name + "_image")
    image.find(NS + "init_from").text = texture
    images.append(image)
    effects = root.find(NS + "library_effects")
    effect = deepcopy(effects[0])
    effect.set("id", name + "_effect")
    effect.find(".//" + NS + "surface/" + NS + "init_from").text = name + "_image"
    effects.append(effect)
    materials = root.find(NS + "library_materials")
    material = deepcopy(materials[0])
    material.set("id", name)
    material.set("name", name)
    material.find(NS + "instance_effect").set("url", "#" + name + "_effect")
    materials.append(material)


def attach_sword(root, folder, archive, weapon):
    item = {"wooden_sword": "wood_sword", "iron_sword": "iron_sword",
            "diamond_sword": "diamond_sword", "enchanted_diamond_sword": "diamond_sword"}[weapon]
    filename = item + ".png"
    (folder / filename).write_bytes(archive.read("vfx/items/" + filename))
    add_material(root, "heldSword", filename)
    library = root.find(NS + "library_geometries")
    original = "rightArm_001-mesh"
    name = "heldSword-mesh"
    geometry = deepcopy(library.find(f"{NS}geometry[@id='{original}']"))
    remap_ids(geometry, original, name)
    geometry.set("name", name)
    mesh = geometry.find(NS + "mesh")
    data = {
        # Arm-local plane: +Y points forward and +Z points up.
        # The pommel is near UV (.08, .08). Center it in the right hand.
        "positions": (".0625 -.05 -.65  .0625 .59 -.65  .0625 .59 -.01  .0625 -.05 -.01", 4),
        "normals": ("1 0 0  -1 0 0", 2),
        "map-0": ("0 0  1 0  1 1  0 1", 4),
    }
    for suffix, (values, count) in data.items():
        source = mesh.find(f"{NS}source[@id='{name}-{suffix}']")
        array = source.find(NS + "float_array")
        array.text = values
        array.set("count", str(len(values.split())))
        source.find(".//" + NS + "accessor").set("count", str(count))
    triangles = mesh.find(NS + "triangles")
    triangles.set("material", "heldSword")
    triangles.set("count", "4")
    triangles.find(NS + "p").text = "0 0 0 2 0 2 1 0 1 0 0 0 3 0 3 2 0 2 0 1 0 1 1 1 2 1 2 0 1 0 2 1 2 3 1 3"
    library.append(geometry)
    arm = root.find(f".//{NS}node[@id='rightArm']")
    node = ET.SubElement(arm, NS + "node", {"id": "heldSwordNode", "name": "heldSwordNode"})
    source = arm.find(f"{NS}instance_geometry[@url='#{original}']")
    if source is None:
        source = arm.find(f".//{NS}instance_geometry[@url='#{original}']")
    piece = deepcopy(source)
    piece.set("url", "#" + name)
    piece.set("name", "heldSword")
    binding = piece.find(".//" + NS + "instance_material")
    binding.set("target", "#heldSword")
    binding.set("symbol", "heldSword")
    node.append(piece)


def stages(demon, archive):
    folder = (ROOT / demon["model"]).parent
    equipped = {}
    for stage in demon["gearProgression"]:
        gear = stage["gear"]
        tier = next((t for t in ("leather", "iron", "gold", "diamond") if t in gear), None)
        slot = next((s for s in SLOTS if gear.endswith(s)), None)
        if slot and tier:
            equipped[slot] = tier
        elif demon["id"] == "MinecraftZombie" and gear != "none":
            slots = {
                "rotten_scraps": {"chestplate": "leather"},
                "leather_scraps": dict.fromkeys(SLOTS, "leather"),
                "iron_scraps": dict.fromkeys(SLOTS, "iron"),
                "gold_scraps": dict.fromkeys(SLOTS, "gold"),
                "diamond_shards": dict.fromkeys(SLOTS, "diamond"),
                "full_rotten_iron": dict.fromkeys(SLOTS, "diamond"),
                "corrupted_diamond": dict.fromkeys(SLOTS, "diamond"),
                "undead_champion": dict.fromkeys(SLOTS, "diamond"),
                "apocalypse_zombie": dict.fromkeys(SLOTS, "diamond"),
            }
            equipped.update(slots[gear])
        elif gear == "diamond_sword":
            # This threshold follows the complete iron set and precedes diamond armor.
            equipped.update(dict.fromkeys(SLOTS, "gold"))
        elif gear in ("full_diamond", "enchanted_diamond"):
            equipped.update(dict.fromkeys(SLOTS,"diamond"))
        stage.pop("texture", None)
        stage.pop("model", None)
        weapon = stage.get("weapon") if demon["id"] == "Steve" else None
        if not equipped and not weapon:
            continue
        dest = folder / f"gear-{stage['level']:02}"
        dest.mkdir(exist_ok=True)
        model = ET.parse(folder / "steve.dae")
        root = model.getroot()
        copyfile(folder / "steve.png", dest / "steve.png")
        for piece, material in equipped.items():
            layer = 2 if piece == "leggings" else 1
            key = material + "_layer_" + str(layer)
            filename = key + ".png"
            path = "vfx/models/armor/" + filename
            raw = archive.read(path)
            if material == "leather":
                reference = {
                    1: "d538b141-b82d-45a4-bbc3-39df90c859ee.webp",
                    2: "b1396e48-1194-44fd-a145-272972587649.png",
                }[layer]
                image = Image.open(ROOT / "docs/referencias/minecraft" / reference)
                image.convert("RGBA").save(dest / filename)
            else:
                (dest / filename).write_bytes(raw)
            add_material(root, piece, filename)
            for part in SLOTS[piece]:
                add_piece(root, piece, part, piece)
        if weapon:
            attach_sword(root, dest, archive, weapon)
        model.write(dest / "steve.dae", encoding="utf-8", xml_declaration=True)
        stage["model"] = (dest / "steve.dae").relative_to(ROOT).as_posix()
    for old in folder.glob("gear-*.png"):
        old.unlink()


def main():
    catalog = ROOT / "catalog/demons.json"
    data = json.loads(catalog.read_text())
    with ZipFile(ROOT / "docs/referencias/misc.zip") as archive:
        for demon in data["demons"]:
            if demon["id"] in ("Steve", "MinecraftZombie"):
                stages(demon, archive)
    catalog.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n")


if __name__ == "__main__":
    main()
