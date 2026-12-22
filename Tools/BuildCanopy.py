"""Import the original 4K hedge, orchard and verge atlas and author its cutout shader."""
import os
import struct
import unreal as ue


root = "/Game/Art/Morning"
base = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Saved", "Checks", "CanopySource")
assets = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
names = ["T_Canopy"]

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
        raise RuntimeError("Canopy map missing or name occupied: " + path)
    normal = name.endswith("_N")
    settings = {
        "compression_settings": (ue.TextureCompressionSettings.TC_NORMALMAP if normal
                                 else ue.TextureCompressionSettings.TC_BC7),
        "srgb": not normal, "lod_bias": 0, "max_texture_size": 4096, "never_stream": False,
        "address_x": ue.TextureAddress.TA_WRAP, "address_y": ue.TextureAddress.TA_WRAP,
    }
    if not normal:
        settings["compression_no_alpha"] = False  # unassociated coverage in A
    for key, value in settings.items():
        if texture.get_editor_property(key) != value:
            texture.set_editor_property(key, value)
    if not assets.save_loaded_asset(texture, only_if_is_dirty=True):
        raise RuntimeError("Cannot save " + path)
    # The editor may show the async compilation proxy until the commandlet exits.
    # The full resolution is checked again in ReportMaterials after the cook.
    ue.log("Canopy current preview %d x %d" % (texture.blueprint_get_size_x(), texture.blueprint_get_size_y()))

lib=ue.MaterialEditingLibrary
matname="M_WatchCanopy"
if assets.does_asset_exist(root+"/"+matname):
    raise RuntimeError("Use a new graph name instead of changing an existing asset")
mat=tools.create_asset(matname,root,ue.Material,ue.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes",True)
mat.set_editor_property("two_sided",True)
mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_MASKED)
mat.set_editor_property("opacity_mask_clip_value",.29)
def make(kind,x,y,**fields):
    node=lib.create_material_expression(mat,getattr(ue,"MaterialExpression"+kind),x,y)
    for key,value in fields.items():
        node.set_editor_property(key,value)
    return node

def connect(a,b,socket,pin=""):
    if not lib.connect_material_expressions(a,pin,b,socket):
        raise RuntimeError("Pin failed "+pin+" > "+socket)

def out(node,name):
    if not lib.connect_material_property(node,"",getattr(ue.MaterialProperty,"MP_"+name)):
        raise RuntimeError("Output failed "+name)

def custom(x,y,name,channels,code,slots):
    pins=[]
    for key,_ in slots:
        i=ue.CustomInput()
        i.set_editor_property("input_name",key)
        pins.append(i)
    node=make("Custom",x,y,description=name,inputs=pins,output_type=getattr(ue.CustomMaterialOutputType,"CMOT_FLOAT"+channels),code=code)
    for key,src in slots:
        if isinstance(src,tuple):
            connect(src[0],node,key,src[1])
        else:
            connect(src,node,key)
    return node


uv=make("TextureCoordinate",-1950,-720)
mask=make("TextureCoordinate",-1950,-490,coordinate_index=1)
vertex=make("VertexColor",-1200,-1110)
def scalar(y,name,default):
    return make("ScalarParameter",-1950,y,parameter_name=name,default_value=default)
clock=scalar(-60,"RiverTime",0.)
rain=scalar(140,"Rain",0.)
wind=scalar(340,"Breeze",0.)
glow=scalar(540,"Moon",0.)
leaf=make("TextureSampleParameter2D",-1290,-740,parameter_name="Leaves",texture=texture,
    sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
connect(uv,leaf,"UVs")
body=custom(-880,-1120,"Brush strokes, caught rain and blue hour","3","""
float3 body=Face.rgb;
float lamp=dot(body,float3(.224,.678,.098));
float3 cold=lerp(body,float3(lamp*.46,lamp*.72,lamp*.85),.44);
float3 base=lerp(body,cold*float3(.78,.89,.98),Dark);
float wet=saturate(Rainfall*(.39+.4*Paint.g));
return saturate(base*Paint.rgb*1.55*(1-.21*wet));
""",[("Face",vertex),("Paint",(leaf,"RGB")),("Rainfall",rain),("Dark",glow)])
# Transmitted light is deliberately weak at night. Openings in a sprig stay
# transparent, so light and sky can break the outer edge of the solid crown.
fill=custom(-445,-860,"Reflected sky on leaf undersides","3","""
return Tint*lerp(float3(.114,.132,.105),float3(.016,.021,.032),Dark);
""",[("Tint",body),("Dark",glow)])
finish=custom(-448,-432,"Waxy cuticle","1","""
return lerp(.91,.48,saturate(Rainfall*.9+Grain*.16));
""",[("Rainfall",rain),("Grain",(leaf,"G"))])
# UV1.y is the same X projection used by the old coloured crowns. It
# remains continuous across atlas tiles, even on overlapping quads.
motion=custom(-457,186,"Wind down the valley and small leaf movement","3","""
float ground=Tip.y;
float eddy=sin(ground*.61+Ticks*1.82);
float heave=sin(ground*.071+Ticks*.88+eddy*.6);
float breath=(.26+.84*Gusts)*(heave*6.+eddy*2.5);
float flutter=sin(ground*2.1+Ticks*5.1)*(.37+.76*Gusts)*saturate(Tip.x);
return float3(breath*.55,breath,-abs(eddy)*1.03+flutter)*Tip.x;
""",[("Tip",mask),("Ticks",clock),("Gusts",wind)])
out(body,"BASE_COLOR")
out(fill,"EMISSIVE_COLOR")
out(finish,"ROUGHNESS")
out(motion,"WORLD_POSITION_OFFSET")
if not lib.connect_material_property(leaf,"A",ue.MaterialProperty.MP_OPACITY_MASK):
    raise RuntimeError("Coverage did not connect")
lib.recompile_material(mat)
if not assets.save_loaded_asset(mat,only_if_is_dirty=False):
    raise RuntimeError("Canopy graph save failed")
ue.log("CANOPY READY T_Canopy 4096 x 4096 BC7")
