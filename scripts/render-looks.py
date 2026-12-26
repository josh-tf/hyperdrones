"""Finished renders of the drones and ports with our parts, in the game's textures. Headless Blender 4.3:

    blender -b --factory-startup --python scripts/render-looks.py -- <out dir> <drone|port> <tier> [size] [clear]

clear: only the first view, on nothing, for scripts/make-banner.mjs. Reads assets/*.obj (make-models.py) and the game's files; the port also needs hypermachines' export for the shared decals.
"""
import sys
from pathlib import Path

import bpy

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent / "tools/blender-parts"))
sys.path.insert(0, str(ROOT / "scripts"))
from parts import *  # noqa: E402,F403
from tiers import TIERS  # noqa: E402

STATION = ROOT / "vanilla/Exports/FactoryGame/Content/FactoryGame/Buildable/Factory/DroneStation"
SHARED = ROOT.parent / "hypermachines/vanilla/Exports/FactoryGame/Content/FactoryGame"
VIEWS = {"drone": ((1, -.9, .55), (-1, .75, .5), (-.55, -.7, -.8)), "port": ((.55, -1, .85),)}


def drone_material():
    material = bpy.data.materials.new("drone_look")
    material.use_nodes = True
    nodes, links = material.node_tree.nodes, material.node_tree.links
    shader = nodes["Principled BSDF"]
    for kind in ("BC", "Refl"):
        image = nodes.new("ShaderNodeTexImage")
        image.image = bpy.data.images.load(str(STATION / ("Textures/TX_DroneTransport_%s.png" % kind)))
        if kind == "BC":
            # Its alpha says where paint goes: about .4 the primary colour, about .1 the secondary, 1 none.
            image.image.alpha_mode = "CHANNEL_PACKED"
            colour = image.outputs[0]
            for paint, value in zip(PAINT, (.4, .1)):
                on, mix = nodes.new("ShaderNodeMath"), nodes.new("ShaderNodeMix")
                on.operation = "COMPARE"
                on.inputs[1].default_value, on.inputs[2].default_value = value, .13
                mix.data_type, mix.blend_type = "RGBA", "MULTIPLY"
                links.new(image.outputs[1], on.inputs[0])
                links.new(on.outputs[0], mix.inputs[0])
                links.new(colour, mix.inputs[6])
                mix.inputs[7].default_value = (*paint, 1)
                colour = mix.outputs[2]
            links.new(colour, shader.inputs["Base Color"])
            continue
        image.image.colorspace_settings.name = "Non-Color"
        split = nodes.new("ShaderNodeSeparateColor")
        links.new(image.outputs[0], split.inputs[0])
        links.new(split.outputs[0], shader.inputs["Metallic"])
        links.new(split.outputs[1], shader.inputs["Roughness"])
    return material


out, kind, tier, size = (sys.argv[sys.argv.index("--") + 1:] + ["1400"])[:4]
clear = sys.argv[-1] == "clear"
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(STATION / "Mesh" / ("SK_DroneTransport_01.glb" if kind == "drone" else "SM_DroneStation_01.glb")))
game = []
for obj in list(bpy.data.objects):
    if obj.type == "MESH" and not obj.name.startswith("S"):
        bpy.data.objects.remove(obj)  # the importer's bone marker
    elif obj.type == "MESH":
        obj.scale = (100,) * 3
        game.append(obj)
print("SLOTS", [s.material.name for o in game for s in o.material_slots if s.material])
colour = linear(TIER_COLOURS[TIERS.index(tier)])
game_look(game, [], colour, SHARED)
if kind == "drone":
    for obj in game:
        for slot in obj.material_slots:
            slot.material = drone_material()
light, factory = bpy.data.materials["glow_look"], bpy.data.materials["factory_look"]
for path in sorted((ROOT / "assets").glob("SM_HyperDrone%s_*.obj" % tier if kind == "drone" else "SM_HyperDronePort%s.obj" % tier)):
    before = set(bpy.data.objects)
    bpy.ops.wm.obj_import(filepath=str(path), forward_axis="Y", up_axis="Z")
    for obj in set(bpy.data.objects) - before:
        for slot in obj.material_slots:
            slot.material = light if slot.material.name.startswith("light") else factory
bpy.context.view_layer.update()
render_look(str(Path(out) / (kind + tier)), VIEWS[kind][:1] if clear else VIEWS[kind], int(size), None, 1.3 if kind == "drone" else 1.2, clear=clear)
