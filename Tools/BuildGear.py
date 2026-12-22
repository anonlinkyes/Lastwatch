"""Import original hand, steel or fur maps. Leave M_FrontierMorning intact."""
import os
import struct
import unreal as ue


root = "/Game/Art/Morning"
base = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Saved", "Checks", "GearSource")
assets = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
names = ["T_" + finish + "_" + layer for finish in ("Saddle", "Flint") for layer in ("CR", "N")]
if "-PeltOnly" in ue.SystemLibrary.get_command_line():
    names = ["T_GuardHair_CR", "T_GuardHair_N"]
if "-MercyOnly" in ue.SystemLibrary.get_command_line():
    base = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Build", "ArtSource")
    names = ["T_" + finish + "_" + layer for finish in
             ("WeatheredSkin", "Herringbone", "Limewash", "FerryEnamel") for layer in ("CR", "N")]

if "-CartTrack" in ue.SystemLibrary.get_command_line():
    base = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Build", "ArtSource")
    names = ["T_CartTrack_CR", "T_CartTrack_N"]

# Refuse a missing or truncated bake before touching any packages.
for name in names:
    source = os.path.join(base, name + ".tga")
    with open(source, "rb") as stream:
        header = stream.read(18)
    if (os.path.getsize(source) != 18 + 4096 * 4096 * 4 or header[:3] != bytes([0, 0, 2])
            or struct.unpack_from("<HHBB", header, 12) != (4096, 4096, 32, 40)):
        raise RuntimeError("Expected a complete top-origin BGRA8 4096 master: " + source)

assets.make_directory(root)
for name in names:
    path = root + "/" + name
    if not assets.does_asset_exist(path):
        task = ue.AssetImportTask()
        for key, value in {
            "filename": os.path.join(base, name + ".tga"),
            "destination_path": root, "destination_name": name,
            "automated": True, "replace_existing": False, "save": False,
        }.items():
            task.set_editor_property(key, value)
        tools.import_asset_tasks([task])
    texture = assets.load_asset(path)
    if not isinstance(texture, ue.Texture2D):
        raise RuntimeError("Equipment map missing or name occupied: " + path)
    normal = name.endswith("_N")
    settings = {
        "compression_settings": (ue.TextureCompressionSettings.TC_NORMALMAP if normal
                                 else ue.TextureCompressionSettings.TC_BC7),
        "srgb": not normal, "lod_bias": 0, "max_texture_size": 4096, "never_stream": False,
        "address_x": ue.TextureAddress.TA_WRAP, "address_y": ue.TextureAddress.TA_WRAP,
    }
    if not normal:
        settings["compression_no_alpha"] = False  # linear roughness in A
    for key, value in settings.items():
        if texture.get_editor_property(key) != value:
            texture.set_editor_property(key, value)
    if not assets.save_loaded_asset(texture, only_if_is_dirty=True):
        raise RuntimeError("Cannot save " + path)
    if (texture.blueprint_get_size_x(), texture.blueprint_get_size_y()) != (4096, 4096):
        raise RuntimeError("Unexpected resolution: " + path)
    ue.log("GEAR TEXTURE " + name + " 4096 x 4096 " + ("BC5 normal" if normal else "BC7 color + roughness"))
ue.log("GEAR TEXTURES READY")
