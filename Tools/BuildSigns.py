"""Painted timber signs. Import the native atlas and relief from Letterpress."""
import os
import unreal as ue

root = "/Game/Art/Morning"
source = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Build", "ArtSource")
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
lib = ue.MaterialEditingLibrary


def load(name, normal):
    path = root + "/" + name
    if not assets.does_asset_exist(path):
        task = ue.AssetImportTask()
        for k, value in dict(filename=os.path.join(source, name + ".tga"),
                             destination_path=root, destination_name=name, automated=True,
                             replace_existing=False, save=False).items():
            task.set_editor_property(k, value)
        tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not isinstance(tex, ue.Texture2D):
        raise RuntimeError("Cannot import sign shop source " + name)
    for k, value in dict(compression_settings=(ue.TextureCompressionSettings.TC_NORMALMAP if normal
                                               else ue.TextureCompressionSettings.TC_BC7),
                         srgb=not normal, max_texture_size=4096, lod_bias=0, never_stream=False,
                         address_x=ue.TextureAddress.TA_CLAMP, address_y=ue.TextureAddress.TA_CLAMP).items():
        tex.set_editor_property(k, value)
    if not assets.save_loaded_asset(tex, only_if_is_dirty=False):
        raise RuntimeError("Cannot save " + path)
    if (tex.blueprint_get_size_x(), tex.blueprint_get_size_y()) != (4096, 4096):
        raise RuntimeError("Unexpected dimensions for " + name)
    ue.log("GEAR TEXTURE " + name + " 4096 x 4096")
    return tex


def sign_material():
    art = load("T_MercySigns_CR", False)
    normal_map = load("T_MercySigns_N", True)
    name = "M_Signpaint"
    if assets.does_asset_exist(root+"/"+name):
        mat = assets.load_asset(root+"/"+name)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(name, root, ue.Material, ue.MaterialFactoryNew())


    def expression(kind, x, y, **attributes):
        node = lib.create_material_expression(mat, getattr(ue, "MaterialExpression" + kind), x, y)
        for k, v in attributes.items():
            node.set_editor_property(k, v)
        return node


    def output(node, pin, channel):
        if not lib.connect_material_property(node, pin, getattr(ue.MaterialProperty, "MP_" + channel)):
            raise RuntimeError("Cannot write sign material " + channel)


    albedo = expression("TextureSampleParameter2D", -770, -300, parameter_name="Paint",
                        texture=art, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
    normal = expression("TextureSampleParameter2D", -420, 240, parameter_name="Carving",
                        texture=normal_map, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    bounce = expression("Multiply", -340, -90, const_b=.085)
    if not lib.connect_material_expressions(albedo, "RGB", bounce, "A"):
        raise RuntimeError("Missing paint response")
    output(albedo, "RGB", "BASE_COLOR")
    output(albedo, "A", "ROUGHNESS")
    output(normal, "RGB", "NORMAL")
    output(bounce, "", "EMISSIVE_COLOR")
    lib.recompile_material(mat)
    if not assets.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Cannot save sign paint")
    ue.log("SIGNPAINT MATERIAL READY")


if "-mercypaper" in ue.SystemLibrary.get_command_line().lower().split():
    load("T_MercyPaper_CR", False)
    load("T_MercyPaper_N", True)
    ue.log("PRINTS READY")
else:
    sign_material()
