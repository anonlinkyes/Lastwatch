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
for design in ["SnowSlab", "TidalSand", "SaltTide", "BurntBark"]:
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
        # A shader iteration must leave previously imported source maps intact.
        specifications={"compression_settings":encoding,"srgb":not is_normal,
                        "lod_bias":0,"max_texture_size":4096,"never_stream":False}
        for key,value in specifications.items():
            if tex.get_editor_property(key)!=value:
                tex.set_editor_property(key,value)
        if not assets.save_loaded_asset(tex,only_if_is_dirty=True):
            raise RuntimeError("Cannot save "+path)
        ue.log("LIVING VALLEY TEXTURE "+name+" "+str(tex.blueprint_get_size_x())+" x "+str(tex.blueprint_get_size_y()))
        textures[name]=tex

# A material used by native CDOs is rooted for the lifetime of a commandlet.
# Do not clear its expressions. Keep each revision available for comparison.
matname="M_LivingValleyDusk"
if assets.does_asset_exist(root+"/"+matname):
    raise RuntimeError("Material already present. Choose a new revision name for a different graph.")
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

# Use two tiling frequencies from the same original colour and normal pair.
# All coordinates are authored in metres. Secondary coordinates are wind
# weights and tide depth, so no displaced world position feeds back into WPO.
uv=make("TextureCoordinate",-1950,-720)
mask=make("TextureCoordinate",-1950,-490,coordinate_index=1)
vertex=make("VertexColor",-730,-1100)
eye=make("CameraVectorWS",-695,-875)
def scalar(y,name,default):
    return make("ScalarParameter",-1950,y,parameter_name=name,default_value=default)
kind=scalar(-260,"Surface",1.)
clock=scalar(-60,"RiverTime",0.)
rain=scalar(140,"Rain",0.)
wind=scalar(340,"Breeze",0.)
glow=scalar(540,"Moon",0.)
grain=[("BaseUV",uv),("Site",kind),("Ticks",clock)]
a=custom(-1590,-825,"Cut of the current","2","""
float2 q=BaseUV*float2(.226,.23);
if (Site>1.5 && Site<2.5) q *= .76;
if (Site>2.5 && Site<3.5) q=BaseUV*float2(.081,.087)+Ticks*float2(.015,-.008);
if (Site>3.5) q *= 1.91;
return q;
""",grain)
b=custom(-1590,-215,"Cross grain","2","""
float2 q=float2(.8*BaseUV.x+.6*BaseUV.y,.8*BaseUV.y-.6*BaseUV.x);
if (Site>2.5 && Site<3.5) return q*float2(.18,.135)+Ticks*float2(-.009,.022);
return q*(Site>3.5 ? .18 : .057)+float2(.15,.62);
""",grain)
def sample(coord,y):
    cr=make("TextureSampleParameter2D",-1180,y,parameter_name="Pigment",texture=textures["T_SnowSlab_CR"],
        sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
    n=make("TextureSampleParameter2D",-945,y+240,parameter_name="Relief",texture=textures["T_SnowSlab_N"],
        sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    connect(coord,cr,"UVs")
    connect(coord,n,"UVs")
    return cr,n
c1,n1=sample(a,-710)
c2,n2=sample(b,-36)

body=custom(-435,-872,"Reed, drift and sunken shelf","3","""
float3 pigment=Face.rgb;
float3 chip=saturate(Primary.rgb*.76+Worn.rgb*.24);
float3 marks=clamp(chip*1.92,.21,1.8);
float wet=saturate(Rainfall*(.64+Worn.r*.78));
if (Site>2.5 && Site<3.5)
{
    float shallows=1-saturate(Tip.y);
    float fres=pow(1-saturate(abs(Ray.z)),4);
    float3 azure=lerp(float3(.017,.115,.232),float3(.113,.618,.531),shallows);
    float3 sea=lerp(pigment,azure,.31)*marks;
    float foam=smoothstep(.69,.875,chip.g+.11*shallows+.044*Rainfall);
    float3 glint=lerp(float3(.42,.69,.92),float3(.064,.19,.35),Dark);
    sea=lerp(sea,glint,.43*fres);
    sea=lerp(sea,float3(.82,.965,.96),.72*foam);
    return saturate(sea);
}
// Low-value foliage keeps a cut-paper silhouette against the two moons.
if (Site>4.5)
{
    float lum=dot(pigment,float3(.224,.678,.098));
    float3 cool=lerp(pigment,float3(lum*.43,lum*.64,lum*.81),.45);
    float bough=saturate(.40+Tip.x*.61+.15*(Worn.g-.5));
    pigment=lerp(pigment,cool*float3(.77,.91,.98)*(.7+.3*bough),Dark);
    pigment*=lerp(.89,1.05,bough);
}
float shade=Site>4.5 ? .35 : (Site>3.5 ? .88 : .80);
float3 warm=lerp(float3(.87,.946,1.071),float3(1.041,1.018,.951),smoothstep(.48,1.43,marks.g));
if (Site>.5 && Site<1.5) warm=lerp(float3(.82,.89,1.046),float3(1.03,1.02,1.),smoothstep(.27,.73,chip.g));
return saturate(pigment*lerp(float3(1,1,1),marks*warm,shade)*(1-.27*wet));
""",[("Face",vertex),("Ray",eye),("Site",kind),("Tip",mask),("Primary",(c1,"RGB")),("Worn",(c2,"RGB")),("Rainfall",rain),("Dark",glow)])
finish=custom(-453,-482,"Frost and rain","1","""
float grain=Fine*.75+Broad*.25;
if (Site>2.5 && Site<3.5) return clamp(.117+.36*grain,.14,.35);
// The dark troughs of the larger grain hold moisture first. Retain
// dry ridges instead of putting uniform gloss on every tree and rock.
float basin=smoothstep(.11,.36,1.-Broad);
float catchment=Site>4.5 ? .43 : (Site>3.5 ? .68 : 1.);
float wet=saturate(Rainfall*(.39+.87*basin)*catchment);
return clamp(lerp(grain,.20+.19*Fine,wet),.19,.99);
""",[("Fine",(c1,"A")),("Broad",(c2,"A")),("Site",kind),("Rainfall",rain)])
normal=custom(-425,-175,"Broken light","3","""
float2 r=float2(.8*Broad.x-.6*Broad.y,.6*Broad.x+.8*Broad.y);
float gain=Site>4.5 ? .18 : .83;
float2 xy=(Fine.xy+.45*r)*gain;
if(Site>2.5 && Site<3.5) xy=(Fine.xy*1.22+r*.74)*(.76+Rainfall*.23);
return normalize(float3(xy,1.));
""",[("Fine",(n1,"RGB")),("Broad",(n2,"RGB")),("Site",kind),("Rainfall",rain)])
motion=custom(-418,169,"The tide and the west wind","3","""
if (Site>2.5 && Site<3.5)
{
    float roll=sin(Here.x*.94+Here.y*1.4+Ticks*1.85);
    float swell=sin(Here.x*.61-Here.y*.63+Ticks*1.18);
    return float3(0,0,(roll*2.18+swell*3.42)*(.58+Gusts*.52));
}
if(Site<3.5) return float3(0,0,0);
float eddy=sin(Here.x*.61+Here.y*.36+Ticks*1.82);
float heave=sin(Here.y*.51+Ticks*.88+eddy*.6);
float breath=(.26+.84*Gusts)*(heave*6.+eddy*2.5);
return float3(breath*.55,breath,-abs(eddy)*1.03)*Tip.x;
""",[("Here",uv),("Tip",mask),("Site",kind),("Ticks",clock),("Gusts",wind)])
out(body,"BASE_COLOR")
out(normal,"NORMAL")
out(finish,"ROUGHNESS")
out(motion,"WORLD_POSITION_OFFSET")
lib.recompile_material(mat)
if not assets.save_loaded_asset(mat,only_if_is_dirty=False):
    raise RuntimeError("Living valley material save failed")
ue.log("LIVING VALLEY READY")
