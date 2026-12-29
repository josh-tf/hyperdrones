"""Builds the parts Hyperdrones bolts onto the game's drone port and drone, one set per tier, and the build menu icons. Headless Blender 4.3:

    blender -b --factory-startup --python scripts/make-models.py [-- preview-dir [tier ...] [drones]]

Output: assets/SM_HyperDronePort<tier>.obj and SM_HyperDrone<tier>_<bone>.obj (imported by make-assets.py), assets/T_HyperdronesLight*.png, assets/icons/ and
assets/bounds.json, all committed, so a build needs none of this. It needs the shared parts kit (../tools/blender-parts) and the game's
files (tools/asset-export/export.sh hyperdrones/vanilla Buildable/Factory/DroneStation; Coffee Stain's, kept out of git).

Places measured with tools/model-survey (cm, the game's mesh as Blender imports it): deck z 418 for |x| < 1200, y -1200..400, its front corners
cut; drones land at (0, 0), coming in low over the open front (-y), so nothing stands tall there; upper deck z 800 behind y 400 (rails to
905); tower x -970..-640, y 630..980 from the deck to z 760, its head x -930..-760, y 690..930 for z 1100..1290 under a mast to 1484; fuel
arm x 930..1080, |y| < 80 to z 770.

The drone flies toward +x: body |y| < 120 to z 100, twin engines y +-52 behind x -200, wings to y +-755 with fans at (0, +-355) and
(-8, +-581), clamps x -160..-79 and 79..160 below z -35, cargo below z -64. Its wings are bones, so their parts are models of their own.
"""
import json
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent / "tools/blender-parts"))
sys.path.insert(0, str(ROOT / "scripts"))
from parts import *  # noqa: E402,F403
from tiers import TIERS  # noqa: E402

VANILLA = ROOT / "vanilla/Exports/FactoryGame/Content/FactoryGame/Buildable/Factory"
LIMITS = ((-1205, -1200, 0), (1205, 1262, 1500))  # the game's own mesh
DRONE_LIMITS = ((-345, -770, -75), (290, 770, 160))  # about the game's: ports are built to fit it
FLUX = 7
DECK = 418


def deck_lights(tier):
    """Flat strips on the corners of the deck's painted lines: the pad's outline, then the square round the hatch. Longer each tier."""
    side, front, back, square = 917, 527, 474, 402  # the middle of the paint; its cut corners run (front, -side) to (side, -front)
    n = 110 + 15 * tier
    k = n / 2 ** .5
    for t, path in ((1, ((front - n, -side), (front, -side), (front + k, -side + k))), (2, ((side - k, -front - k), (side, -front), (side, -front + n))),
                    (3, ((side, back - n), (side, back), (side - n, back))), (5, ((square - n, -square), (square, -square), (square, -square + n))),
                    (6, ((square - n, square), (square, square), (square, square - n))), (FLUX, ((0, -side), (120, -side)))):
        if tier < t:
            continue
        for mirror in (-1, 1):
            for a, b in zip(path, path[1:]):
                a, b = Vector((mirror * a[0], a[1])), Vector((mirror * b[0], b[1]))
                at, turn = (a + b) / 2, math.atan2(*(b - a).yx)
                box((*at, DECK + 3), ((b - a).length + 14, 32, 6), "steel", 1, turn)
                box((*at, DECK + 6), ((b - a).length + 4, 20, 6), "glow", 1, turn)


def port(tier, game):
    deck_lights(tier)
    head = lambda x, y: -960 < x < -740 and 660 < y < 960
    foot = lambda x, y: -1000 < x < -610 and 600 < y < 1000
    for z, t in ((1200, 1), (1250, 3), (1150, 5)):  # bands round the tower's head
        if tier >= t:
            hug(section(game, z, head), z, 12)
    for z, t in ((700, 2), (520, 4)):  # and its foot
        if tier >= t:
            hug(section(game, z, foot), z, 14)
    arm = lambda x, y: 900 < x < 1100 and abs(y) < 120
    if tier >= 3:  # the fuel arm
        hug(section(game, 700, arm), 700, 12)
    if tier >= 5:  # beacons on the upper deck's back corners
        for x in (-1120, 1120):
            beacon(x, 1130, ground(x, 1130, 870), 18, 110)
    if tier >= 6:  # and low ones at the front of the pad
        for x in (-1120, 1120):
            beacon(x, -1000, ground(x, -1000, 470), 18, 60)
    if tier == FLUX:  # a second band on the arm
        hug(section(game, 640, arm), 640, 12)


def surface(x, y, up=1):
    """Height of the drone's skin at (x, y), from above or (up=-1) from below."""
    hit, where, *_ = bpy.context.scene.ray_cast(bpy.context.view_layer.depsgraph, Vector((x, y, 400 * up)), Vector((0, 0, -up)))
    if not hit:
        raise RuntimeError("Nothing of the drone at %s, %s" % (x, y))
    return where.z


def skin(game, x):
    """The upper outline of the body where it crosses the plane x, as (y, z) from one side over the top to the other."""
    points = []
    for obj in game:
        at = [obj.matrix_world @ v.co for v in obj.data.vertices]
        for edge in obj.data.edges:
            a, b = (at[i] for i in edge.vertices)
            if (a.x - x) * (b.x - x) < 0:
                c = a.lerp(b, (x - a.x) / (b.x - a.x))
                if abs(c.y) < 125 and c.z > -15:
                    points.append((c.y, c.z))
    return grow(hull(points), 0)


def arch(outline, x, width, near, far, cell):
    """A strip over the body: outline pushed out from near to far, width along x, open underneath."""
    inner, outer = grow(outline, near), grow(outline, far)
    low = min(z for _, z in outline)
    bm = bmesh.new()
    rings = [[bm.verts.new((x + side * width / 2, y, z)) for y, z in shape] for shape in (inner, outer) for side in (-1, 1)]
    for i, j in ((i, (i + 1) % len(outline)) for i in range(len(outline))):
        if outline[i][1] < low + 4 and outline[j][1] < low + 4:
            continue  # the underside, where the cargo hangs
        for a, b in ((0, 1), (1, 3), (3, 2), (2, 0)):
            bm.faces.new((rings[a][i], rings[a][j], rings[b][j], rings[b][i]))
    bmesh.ops.holes_fill(bm, edges=[e for e in bm.edges if e.is_boundary], sides=4)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return add(bm, cell)


def engine(tail, y, z, radius, length):
    """A jet lying along x, its nozzle at tail."""
    r = radius
    for profile, cell in (([(r * .62, 2), (r * .84, 0), (r, 26), (r, 34), (r * .62, 34)], "steel"), ([(0, 12), (r * .62, 12), (r * .62, 16), (0, 16)], "glow"),
                          ([(0, 34), (r * .92, 34), (r * .92, length - r), (r * .7, length - r * .35), (r * .3, length), (0, length)], "primary"),
                          ([(r * .8, 52), (r + 1, 52), (r + 1, 62), (r * .8, 62)], "glow"), ([(r * .8, 47), (r + 3, 47), (r + 3, 52), (r * .8, 52)], "steel"),
                          ([(r * .8, 62), (r + 3, 62), (r + 3, 67), (r * .8, 67)], "steel")):
        lathe(0, 0, profile, cell, 24).matrix_world = Matrix.Translation((tail, y, z)) @ Matrix.Rotation(math.radians(90), 4, "Y")


def wing(tier, side):
    at = {(x, y, up): surface(x, side * y, up) for x, y in ((0, 355), (-8, 581)) for up in (-1, 1)}
    fans = [(-8, 581, 70, 82, 2), (0, 355, 98, 113, 3)]
    skins = {(x, y, up): surface(x + near + 6, side * y, up) for x, y, near, _, _ in fans for up in (-1, 1)}
    line = [(y, 170 - (y - 160) * .155) for y in range(250, 721, 47)]
    tops = [surface(x, side * y) for y, x in line]
    # Every tier: a light over the wingtip's edge, seen from above and below, between steel clips.
    box((-10, side * 756, -31), (112, 18, 42), "glow", 4)
    for x in (-70, 50):
        box((x, side * 756, -31), (12, 24, 48), "steel", 3)
    for x, y, near, far, t in fans:  # Mk.2 and Mk.3: rings round the fans, seen from above and below
        if tier >= t:
            for up in (-1, 1):
                z = skins[x, y, up]
                for a, b, height, cell in ((near - 4, near, 7, "steel"), (near, far, 5, "glow"), (far, far + 4, 7, "steel")):
                    ring(x, side * y, a, b, *sorted((z - up * 3, z + up * height)), cell, 48, 1)
    if tier == FLUX:  # a strip along the leading edge
        for (y, x), z in zip(line, tops):
            box((x, side * y, z + 1), (22, 44, 8), "steel", 1, side * math.atan(.155))
            box((x, side * y, z + 4), (12, 46, 8), "glow", 1, side * math.atan(.155))


def body(tier, game):
    if tier < 4:
        return
    tops = [(x, y, surface(x, y)) for x in range(-20, 131, 30) for y in (-34, 34)] if tier == FLUX else []
    bands = [skin(game, x) for x in ((62, -205) if tier == FLUX else (62,))]
    for x, outline in zip((62, -205), bands):  # Mk.4: a band over the body; Flux has a second at the tail
        arch(outline, x, 14, 1, 7, "glow")
        for lip in (-10, 10):
            arch(outline, x + lip, 6, 0, 9, "steel")
    if tier >= 5:  # Mk.5: a pair of engines beside the game's
        for side in (-1, 1):
            engine(-335, side * 152, 18, 33, 160)
            box((-245, side * 112, 18), (70, 34, 14), "steel", 3)
    if tier >= 6:  # Mk.6: and a pair on top
        for side in (-1, 1):
            engine(-318, side * 52, 108, 26, 130)
            box((-245, side * 52, 76), (56, 12, 24), "steel", 2)
    for x, y, z in tops:  # strips along the back
        if abs(x - 62) > 26:
            box((x, y, z + 1), (31, 18, 12), "steel", 1)
            box((x, y, z + 4), (31, 10, 12), "glow", 1)


def drone(tier, game):
    """Its parts by the bone they ride on. The skeleton's left wing is the one at Blender's +y."""
    parts = {}
    for bone, build in (("wing_l", lambda: wing(tier, 1)), ("wing_r", lambda: wing(tier, -1)), ("drone", lambda: body(tier, game))):
        before = set(bpy.data.objects)
        build()
        bpy.context.view_layer.update()
        if made := [o for o in bpy.data.objects if o not in before]:
            parts[bone] = made
    return parts


def icon(machine, stock, tier):
    """The game's icon with a tier badge in the tier's colour, at 256 and 512."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE_NEXT"
    scene.render.film_transparent = True
    scene.view_settings.view_transform = "Standard"

    def flat(name, colour=None, image=None):
        material = bpy.data.materials.new(name)
        material.use_nodes = True
        material.surface_render_method = "BLENDED"
        nodes, links = material.node_tree.nodes, material.node_tree.links
        nodes.clear()
        out, emit, mix, clear = (nodes.new(t) for t in ("ShaderNodeOutputMaterial", "ShaderNodeEmission", "ShaderNodeMixShader",
                                                         "ShaderNodeBsdfTransparent"))
        links.new(mix.outputs[0], out.inputs[0])
        links.new(clear.outputs[0], mix.inputs[1])
        links.new(emit.outputs[0], mix.inputs[2])
        if image:
            texture = nodes.new("ShaderNodeTexImage")
            texture.image = bpy.data.images.load(str(image))
            links.new(texture.outputs[0], emit.inputs[0])
            links.new(texture.outputs[1], mix.inputs[0])
        else:
            emit.inputs[0].default_value = (*colour, 1)
            mix.inputs[0].default_value = 1
        return material

    def plane(at, size, material, z=0.0):
        bpy.ops.mesh.primitive_plane_add(size=1, location=(*at, z))
        obj = bpy.context.object
        obj.scale = (*size, 1)
        obj.data.materials.append(material)

    plane((0, 0), (1, 1), flat("stock", image=VANILLA / stock))
    label = "FLUX" if tier == FLUX else "Mk.%d" % tier
    width = .085 * len(label) + .06
    at = (.5 - width / 2 - .02, -.5 + .1)
    plane(at, (width + .02, .18), flat("rim", (.02, .02, .03)), .005)
    plane(at, (width, .16), flat("badge", linear(TIER_COLOURS[tier - 1])), .01)
    bpy.ops.object.text_add(location=(*at, .02))
    text = bpy.context.object
    text.data.body = label
    text.data.font = bpy.data.fonts.load("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf")
    text.data.size, text.data.align_x, text.data.align_y = .13, "CENTER", "CENTER"
    text.data.materials.append(flat("text", (.01, .01, .012)))
    camera = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    camera.data.type, camera.data.ortho_scale = "ORTHO", 1
    camera.location = (0, 0, 5)
    scene.collection.objects.link(camera)
    scene.camera = camera
    for size in (256, 512):
        scene.render.resolution_x = scene.render.resolution_y = size
        scene.render.filepath = str(ROOT / "assets/icons" / ("T_%s%s_%d.png" % (machine, TIERS[tier - 1], size)))
        bpy.ops.render.render(write_still=True)


def finish(name, objects, limits):
    settle(objects)
    low, high = export(ROOT / "assets" / ("SM_%s.obj" % name), objects)
    if any(a < b for a, b in zip(low, limits[0])) or any(a > b for a, b in zip(high, limits[1])):
        raise RuntimeError("%s sticks out of the game's: %s %s" % (name, low, high))
    bounds[name] = [[round(v, 1) for v in low], [round(v, 1) for v in high]]


args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
previews, only = Path(args[0]) if args and args[0] != "-" else None, args[1:]  # "-": no previews
drones_only = "drones" in only
only = [name for name in only if name != "drones"]
(ROOT / "assets/icons").mkdir(parents=True, exist_ok=True)
light_textures(ROOT / "assets", "T_HyperdronesLight", TIERS)
bounds = json.loads((ROOT / "assets/bounds.json").read_text()) if only or drones_only else {}  # a partial run keeps the others'
for tier, name in enumerate(TIERS, 1):
    if only and name not in only:
        continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    game = import_game_mesh(VANILLA / "DroneStation/Mesh/SK_DroneTransport_01.glb")
    game = [o for o in game if o.name.startswith("SK_") or bpy.data.objects.remove(o)]  # the importer's bone marker
    for bone, objects in drone(tier, game).items():
        finish("HyperDrone%s_%s" % (name, bone), objects, DRONE_LIMITS)
    if previews:
        shade_ours(linear(TIER_COLOURS[tier - 1]))
        preview(previews / ("drone" + name), ((1, -.8, .7), (-1, .7, .45), (-.5, -.6, -1)), distance=.95)
    if drones_only:
        continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    game = import_game_mesh(VANILLA / "DroneStation/Mesh/SM_DroneStation_01.glb")
    port(tier, game)
    finish("HyperDronePort" + name, [o for o in bpy.data.objects if o.type == "MESH" and o not in game], LIMITS)
    if previews:
        shade_ours(linear(TIER_COLOURS[tier - 1]))
        preview(previews / name)
    icon("HyperDronePort", "DroneStation/UI/IconDesc_DronePort_512.png", tier)
    icon("HyperDrone", "DroneStation/UI/IconDesc_Drone_512.png", tier)
(ROOT / "assets/bounds.json").write_text(json.dumps(bounds, indent=1))
