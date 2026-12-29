"""Run inside the CSS Unreal Editor: creates Hyperdrones' Blueprint classes, icons and MAM research tree.

Each tier's port and drone are children of the game's (so they keep its hologram, model, animations and behaviour), plus build menu
descriptors, recipes and a research. Names, costs and numbers are set at runtime (Hyperdrones.cpp).
"""
import json
import sys
from pathlib import Path

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from tiers import TIERS, VANILLA  # noqa: E402

tools = unreal.AssetToolsHelpers.get_asset_tools()


def blueprint(name, parent_class):
    if parent_class is None:
        raise RuntimeError("Missing parent class for " + name)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    asset = tools.create_asset(name, "/Hyperdrones", unreal.Blueprint, factory)
    if asset is None:
        raise RuntimeError("Could not create " + name)
    unreal.BlueprintEditorLibrary.compile_blueprint(asset)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError("Could not save " + name)
    return asset


def ours(name):
    return unreal.load_class(None, "/Script/Hyperdrones.Hyperdrones" + name)


port, drone = (unreal.EditorAssetLibrary.load_blueprint_class(VANILLA + name) for name in ("Build_DroneStation", "BP_DroneTransport"))
for tier in TIERS:
    blueprint("Build_HyperDronePort" + tier, port)
    blueprint("BP_HyperDrone" + tier, drone)
    blueprint("Desc_HyperDronePort" + tier, ours("PortDescriptor"))
    blueprint("Desc_HyperDrone" + tier, ours("DroneDescriptor"))
    for name in ("HyperDronePort", "HyperDrone"):
        blueprint("Recipe_" + name + tier, ours("Recipe"))
    blueprint("Research_Hyperdrones" + tier, ours("Research"))

# The MAM research tree: a column of tiers, Mk.1 at the top, each leading to the next. The node
# data is a Blueprint struct, so it is filled in from text with the game's own field names (as Hyperpipes' make-assets.py). Its
# text and icon are set at runtime.
X, Y = "X_2_3FF107F84D30EB52DD50898C7D2CAD67", "Y_4_F18C5B824136D7759146338CAA496F0A"


def coordinate(column, row):
    return "(%s=%d,%s=%d)" % (X, column, Y, row)


tree = blueprint("ResearchTree_Hyperdrones", unreal.FGResearchTree)
tree_class = tree.generated_class()
tree_defaults = unreal.get_default_object(tree_class)
node_class = unreal.EditorAssetLibrary.load_blueprint_class("/Game/FactoryGame/Schematics/Research/BPD_ResearchTreeNode")
nodes = []
COLUMNS = {3: ["Research_Hyperdrones" + tier for tier in TIERS]}
for column, researches in COLUMNS.items():
    for row, research in enumerate(researches):
        data = ["Schematic_27_3663A42446FDB4387D0C81AFC23E225B=\"/Script/Engine.BlueprintGeneratedClass'/Hyperdrones/%s.%s_C'\"" % (research, research),
                "Coordinates_23_5A3DE6C040C7026EDEA49E9CE8612292=" + coordinate(column, row)]
        if row > 0:
            data.append("Parents_20_7A099B96409362536B743BA1CC77C234=(%s)" % coordinate(column, row - 1))
        if row < len(researches) - 1:
            data.append("ChildrenAndRoads_34_758C9E0D4F09DAF4BBAD309358952A0A=((%s, (Points_10_9533B9104470D8E053E7ACA5C4C9F865=(%s))))"
                        % (coordinate(column, row + 1), coordinate(column, row + 1)))
        node = unreal.new_object(node_class, outer=tree_defaults, name=research.replace("Research_", "Node_"))
        struct = node.get_editor_property("mNodeDataStruct")
        struct.import_text("(" + ",".join(data) + ")")
        node.set_editor_property("mNodeDataStruct", struct)
        if research not in node.get_editor_property("mNodeDataStruct").export_text():
            raise RuntimeError("Research node %s did not take its data" % research)
        nodes.append(node)
unreal.FGResearchTree.set_nodes(tree_class, nodes)
unreal.BlueprintEditorLibrary.compile_blueprint(tree)
# set_nodes doesn't mark the asset dirty, and blueprint() saved it already: save regardless, or the nodes are lost.
if not unreal.EditorAssetLibrary.save_loaded_asset(tree, only_if_is_dirty=False):
    raise RuntimeError("Could not save the research tree")
if len(unreal.FGResearchTree.get_nodes(tree.generated_class())) != len(nodes):
    raise RuntimeError("The research tree lost its nodes")

# Models. Ours are drawn beside the game's own mesh (as Hyperdepot's make-assets.py).
assets = Path(__file__).resolve().parents[1] / "assets"
L = unreal.MaterialEditingLibrary
# make-models.py's TIER_COLOURS (Hyperbelt's), linear; at or below 1, brighter washes out.
TIER_COLOURS = [(40, 215, 255), (255, 170, 30), (255, 50, 200), (70, 255, 90), (255, 60, 45), (150, 90, 255), (255, 255, 255)]


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
        raise RuntimeError("Could not save " + asset.get_name())
    return asset


def vanilla(path):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if asset is None:
        raise RuntimeError("Missing game asset: " + path)
    return asset


def import_file(path, folder, options=None):
    task = unreal.AssetImportTask()
    task.filename, task.destination_path = str(assets / path), "/Hyperdrones/" + folder
    task.automated = task.replace_existing = True
    if options:
        task.options, task.factory = options, unreal.FbxFactory()
    tools.import_asset_tasks([task])
    asset = unreal.EditorAssetLibrary.load_asset("/Hyperdrones/%s/%s" % (folder, Path(path).stem))
    if asset is None:
        raise RuntimeError("Import failed: " + path)
    return asset


def light(tier, colour):
    """The game's central storage material with our flat textures, glowing in the tier's colour. Every inherited parameter
    is set on the instance itself: the build gun's materialise effect copies only an instance's own."""
    textures = {}
    for parameter, kind, compression in (("Albedo", "BC", None), ("ReflectionMap", "Refl", unreal.TextureCompressionSettings.TC_MASKS),
                                         ("AOMasks", "AOMasks", unreal.TextureCompressionSettings.TC_MASKS),
                                         ("Normal", "N", unreal.TextureCompressionSettings.TC_NORMALMAP)):
        texture = import_file("T_HyperdronesLight%s_%s.png" % (tier, kind), "Models")
        if compression:
            texture.set_editor_property("srgb", False)
            texture.set_editor_property("compression_settings", compression)
        textures[parameter] = save(texture)
    material = tools.create_asset("MI_HyperdronesLight" + tier, "/Hyperdrones/Models", unreal.MaterialInstanceConstant,
                                  unreal.MaterialInstanceConstantFactoryNew())
    parent = vanilla("/Game/FactoryGame/Buildable/Factory/CentralStorage/Material/MI_CentralStorage_01")
    L.set_material_instance_parent(material, parent)
    for kind in ("texture", "scalar", "vector"):
        get = getattr(L, "get_material_instance_%s_parameter_value" % kind)
        put = getattr(L, "set_material_instance_%s_parameter_value" % kind)
        for parameter in getattr(L, "get_%s_parameter_names" % kind)(parent):
            put(material, parameter, get(material, parameter))
    for parameter, texture in textures.items():
        L.set_material_instance_texture_parameter_value(material, parameter, texture)
    L.set_material_instance_vector_parameter_value(material, "Emissive Color", unreal.LinearColor(*((c / 255) ** 2.2 for c in colour), 1.0))
    L.update_material_instance(material)
    return save(material)


factory_material = vanilla("/Game/FactoryGame/-Shared/Material/MI_Factory_Base_01")
lights = {tier: light(tier, colour) for tier, colour in zip(TIERS, TIER_COLOURS)}
options = unreal.FbxImportUI()
options.import_mesh = True
options.import_as_skeletal = options.import_materials = options.import_textures = False
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.auto_generate_collision = False
options.static_mesh_import_data.generate_lightmap_u_vs = False
options.static_mesh_import_data.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.new_object(unreal.StaticMeshEditorSubsystem)
reduction = unreal.StaticMeshReductionOptions()
reduction.set_editor_property("auto_compute_lod_screen_size", False)
levels = []
# Unreal's reducer pulls single corners out of a shape, so it bends. These distances keep that under a pixel; models under
# 1,500 triangles stay full, as they bent up close.
for triangles, screen in ((1.0, 1.0), (0.5, 0.15), (0.2, 0.05)):
    level = unreal.StaticMeshReductionSettings()
    level.set_editor_property("percent_triangles", triangles)
    level.set_editor_property("screen_size", screen)
    levels.append(level)
reduction.set_editor_property("reduction_settings", levels)
bounds = json.loads((assets / "bounds.json").read_text())


def model(name, tier):
    """Imports make-models.py's OBJ and checks it landed where make-models.py built it: the parts' bounds, in the axes of
    the game's mesh (Blender's Y is Unreal's -Y)."""
    mesh = import_file("SM_%s.obj" % name, "Models", options)
    slots = {"factory": factory_material, "light": lights[tier]}
    for index, slot in enumerate(mesh.static_materials):
        mesh.set_material(index, slots[str(slot.material_slot_name)])
    got = mesh.get_bounds()
    low, high = bounds[name]
    want = [(a + b) / 2 for a, b in zip(low, high)], [(b - a) / 2 for a, b in zip(low, high)]
    want[0][1] = -want[0][1]
    for g, w in ((got.origin, want[0]), (got.box_extent, want[1])):
        if max(abs(a - b) for a, b in zip((g.x, g.y, g.z), w)) > 3:
            raise RuntimeError("%s was imported with the wrong size or axes: %s, wanted centre %s extent %s" % (name, got, *want))
    if mesh.get_num_triangles(0) >= 1500 and editor.set_lods(mesh, reduction) != len(levels):
        raise RuntimeError("Could not make LODs for " + name)
    return save(mesh)


subobjects = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
S = unreal.SubobjectDataBlueprintFunctionLibrary


def component(blueprint, name):
    for handle in subobjects.k2_gather_subobject_data_for_blueprint(blueprint):
        data = subobjects.k2_find_subobject_data_from_handle(handle)
        if str(S.get_variable_name(data)) == name:
            return handle, S.get_object_for_blueprint(data, blueprint)
    return None, None


def root(blueprint):
    for handle in subobjects.k2_gather_subobject_data_for_blueprint(blueprint):
        if S.is_root_component(subobjects.k2_find_subobject_data_from_handle(handle)):
            return handle
    raise RuntimeError(blueprint.get_name() + " has no root component")


# The drones' parts, by the bone they ride on: Hyperdrones.cpp attaches them, as they sit on the skeleton.
for name in sorted(bounds):
    if name.startswith("HyperDrone") and "_" in name:
        model(name, name[len("HyperDrone"):].split("_")[0])

# The port's parts go where the game's mesh sits in its actor. Named angles: a bare list's order is not (roll, pitch, yaw) everywhere.
for tier in TIERS:
    mesh = model("HyperDronePort" + tier, tier)
    building = unreal.EditorAssetLibrary.load_asset("/Hyperdrones/Build_HyperDronePort" + tier)
    handle, reason = subobjects.add_new_subobject(unreal.AddNewSubobjectParams(
        parent_handle=root(building), new_class=unreal.StaticMeshComponent, blueprint_context=building))
    if not S.is_handle_valid(handle):
        raise RuntimeError("Could not add the %s port's parts: %s" % (tier, reason))
    subobjects.rename_subobject(handle, "HyperdronesParts")
    parts = component(building, "HyperdronesParts")[1]
    parts.set_editor_property("static_mesh", mesh)
    parts.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    parts.set_collision_profile_name("NoCollision")
    parts.set_editor_property("relative_rotation", unreal.Rotator(roll=0, pitch=0, yaw=90))
    unreal.BlueprintEditorLibrary.compile_blueprint(building)
    save(building)
    kept = component(building, "HyperdronesParts")[1]
    if kept.static_mesh != mesh or abs(kept.get_editor_property("relative_rotation").yaw - 90) > .1:
        raise RuntimeError("Build_HyperDronePort%s did not keep its parts" % tier)


# Build menu icons: the game's, with a tier badge (make-models.py).
def ui_icon(name):
    icon = import_file("icons/T_%s.png" % name, "Icons")
    icon.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    icon.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    icon.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    icon.set_editor_property("never_stream", True)
    return save(icon)


for name in [kind + tier for kind in ("HyperDronePort", "HyperDrone") for tier in TIERS]:
    descriptor = unreal.EditorAssetLibrary.load_asset("/Hyperdrones/Desc_" + name)
    for size, field in ((256, "mSmallIcon"), (512, "mPersistentBigIcon")):
        unreal.get_default_object(descriptor.generated_class()).set_editor_property(field, ui_icon("%s_%d" % (name, size)))
    unreal.BlueprintEditorLibrary.compile_blueprint(descriptor)
    save(descriptor)
    if unreal.get_default_object(descriptor.generated_class()).get_editor_property("mSmallIcon") is None:
        raise RuntimeError("Desc_%s did not keep its icon" % name)
ui_icon("HyperCategory_128")  # the shared Hyper build menu tab: keep the mods' copies alike
unreal.log("Hyperdrones: classes, research tree, models and icons created")
