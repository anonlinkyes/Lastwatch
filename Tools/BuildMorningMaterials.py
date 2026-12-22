"""UE editor-side import and material graph creation for MaterialLab's TGA masters."""
import os
import unreal as ue

assets = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
root = "/Game/Art/Morning"
lib = ue.MaterialEditingLibrary
base = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Build", "ArtSource")
assets.make_directory(root)
textures = {}
for design in ["RiverShale", "PitchPine", "BlueIron", "Oilskin"]:
    for channel in ("CR", "N"):
        name = "T_" + design + "_" + channel
        path = root + "/" + name
        if not assets.does_asset_exist(path):
            task = ue.AssetImportTask()
            for k, value in {
                "filename":os.path.join(base, name+".tga"),
                "destination_path":root,
                "destination_name":name,
                "automated":True, "replace_existing":False, "save":False,
            }.items():
                task.set_editor_property(k, value)
            tools.import_asset_tasks([task])
        tex = assets.load_asset(path)
        if not tex:
            raise RuntimeError("Missing texture "+name)
        is_normal = channel == "N"
        encoding = ue.TextureCompressionSettings.TC_NORMALMAP if is_normal else ue.TextureCompressionSettings.TC_BC7
        tex.set_editor_property("compression_settings", encoding)
        tex.set_editor_property("srgb", not is_normal)
        tex.set_editor_property("lod_bias", 0)
        tex.set_editor_property("max_texture_size", 4096)
        tex.set_editor_property("never_stream", False)
        if not assets.save_loaded_asset(tex,only_if_is_dirty=False):
            raise RuntimeError("Cannot save "+path)
        ue.log("MORNING TEXTURE "+name+" "+str(tex.blueprint_get_size_x())+" x "+str(tex.blueprint_get_size_y()))
        textures[name]=tex

matname="M_FrontierMorning"
if assets.does_asset_exist(root+"/"+matname):
    mat=assets.load_asset(root+"/"+matname)
    lib.delete_all_material_expressions(mat)
else:
    mat=tools.create_asset(matname,root,ue.Material,ue.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes", True)
mat.set_editor_property("two_sided", True)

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

tint=make("VectorParameter",-890,-615,parameter_name="Color",default_value=ue.LinearColor(1,1,1,1))
vertex=make("VertexColor",-910,-802)
position=make("WorldPosition",-2120,-620)
uv=make("TextureCoordinate",-2120,-400)
kind=make("ScalarParameter",-2120,-190,parameter_name="Surface",default_value=2.0)
bias=make("ScalarParameter",-2120,10,parameter_name="Pitch",default_value=1.0)
detail=make("ScalarParameter",-920,210,parameter_name="Detail",default_value=.94)
rough=make("ScalarParameter",-920,440,parameter_name="Roughness",default_value=.78)
metal=make("ScalarParameter",-450,610,parameter_name="Metal",default_value=0.0)
glow=make("ScalarParameter",-920,670,parameter_name="Glow",default_value=0.0)

# The stationary foreground runs across triangle boundaries. Prop UVs stay
# local so patina never slides on a moving arm or revolving bolt.
coord=custom(-1720,-458,"Grain aligned to the surface","2","""
float2 p = BaseUV*Frequency;
if (Category > 1.5 && Category < 3.5)
    p = (Site.xy+float2(.41,.19)*Site.z) * (Category<2.5 ? .0023 : .00135);
return p;
""",[("BaseUV",uv),("Site",position),("Category",kind),("Frequency",bias)])
color=make("TextureSampleParameter2D",-1300,-480,parameter_name="Pigment",texture=textures["T_RiverShale_CR"],
    sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
norm=make("TextureSampleParameter2D",-1300,-48,parameter_name="Relief",texture=textures["T_RiverShale_N"],
    sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
connect(coord,color,"UVs")
connect(coord,norm,"UVs")
body=custom(-530,-477,"Glazes over the original hand-mixed palette","3","""
float3 paint=BaseTint.rgb*VColor.rgb;
float3 marks=clamp(Grain.rgb*1.69,.19,1.72);
float strength = Category>2.5 && Category<3.5 ? .28 : Amount;
strength *= 1.-.82*saturate(Lamp);
float3 hue = lerp(float3(.886,.947,1.065),float3(1.085,1.024,.951),smoothstep(.41,1.42,marks.g));
return saturate(paint*lerp(float3(1,1,1),marks*hue,strength));
""",[("BaseTint",tint),("VColor",vertex),("Grain",(color,"RGB")),("Category",kind),("Amount",detail),("Lamp",glow)])
finish=custom(-454,-150,"Tarnish breaks highlights","1","""
float strength = Category>2.5 && Category<3.5 ? .12 : Amount;
return clamp(lerp(Binder,Finish,strength*.86),.22,1.);
""",[("Binder",rough),("Finish",(color,"A")),("Amount",detail),("Category",kind)])
normal=custom(-415,179,"Directional impasto","3","""
float strength=Category>2.5 && Category<3.5 ? .13 : Amount*.92;
return normalize(lerp(float3(0,0,1),Bump.rgb,strength));
""",[("Bump",(norm,"RGB")),("Amount",detail),("Category",kind)])
emission=make("Multiply",-310,750)
connect(tint,emission,"A")
connect(glow,emission,"B")
out(body,"BASE_COLOR")
out(normal,"NORMAL")
out(finish,"ROUGHNESS")
out(metal,"METALLIC")
out(emission,"EMISSIVE_COLOR")
lib.recompile_material(mat)
if not assets.save_loaded_asset(mat,only_if_is_dirty=False):
    raise RuntimeError("Material save failed")
ue.log("MORNING MATERIAL READY")
