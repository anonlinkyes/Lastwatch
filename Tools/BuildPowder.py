"""Rebuild the Mercy muzzle gas from our existing 4K fields.
Run with UnrealEditor-Cmd -run=pythonscript. No downloads or external assets.
"""
import unreal as ue

assets=ue.EditorAssetLibrary
tools=ue.AssetToolsHelpers.get_asset_tools()
lib=ue.MaterialEditingLibrary
root="/Game/Art/Morning"
matname="M_MercyBlast"
tex=assets.load_asset(root+"/T_Conjunction")
if not tex or assets.does_asset_exist(root+"/"+matname):
    raise RuntimeError("Missing cloud atlas or existing powder material. Never rewrite a live graph.")
mat=tools.create_asset(matname,root,ue.Material,ue.MaterialFactoryNew())
mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)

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


ray=make("CameraVectorWS",-1550,-1030)
pos=make("WorldPosition",-1550,-880)
front=make("PixelDepth",-1550,-758)
back=make("SceneDepth",-1550,-645)
atlas=make("TextureObjectParameter",-1550,-432,parameter_name="Field",texture=tex,
           sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
def point(y,name):
    return make("VectorParameter",-1550,y,parameter_name=name,default_value=ue.LinearColor(1,1,1,1))
def knob(y,name):
    return make("ScalarParameter",-1550,y,parameter_name=name,default_value=0.)
wind=knob(-194,"SecondsOld")
found=point(-11,"JetCentre")
bound=point(199,"HalfSpan")
forward=point(413,"ViewAxis")
axis=point(636,"Bore")
side=point(880,"Crosswind")
tint=point(1110,"Flame")
offset=knob(1370,"Fleck")
burn=custom(-660,-412,"Flash, side vents and rising gas","4","""

// Single entry face on an oriented box. March through the transparent gas
// to the nearest wall or weapon part in front of the exit face.
float3 bounds=max(ExtentCm.xyz,float3(.01,.01,.01));
float3 eyeRay=-normalize(Sight.xyz);
float3 at=Hit.xyz-OriginCm.xyz;
float3 rise=cross(ForwardAxis.xyz,SideAxis.xyz);
float3 start=clamp(float3(dot(at,ForwardAxis.xyz),dot(at,SideAxis.xyz),dot(at,rise))/bounds,-.99999,.99999);
float3 delta=float3(dot(eyeRay,ForwardAxis.xyz),dot(eyeRay,SideAxis.xyz),dot(eyeRay,rise))/bounds;
float3 exitRay=(1-start*sign(delta))/max(abs(delta),.000001);
float opaque=max(0.,(Beyond-Nearest)/max(.31,dot(eyeRay,SightLine.xyz)));
float cm=min(opaque,min(exitRay.x,min(exitRay.y,exitRay.z)));
float travel=cm*length(delta);
if(travel<.004) return float4(0,0,0,0);
float flash=1-smoothstep(.002,.032,Age);
float haze=smoothstep(.0,.036,Age)*(1-smoothstep(.046,.344,Age));
float time=Age*1.5;
float2 page=frac(float2(.517,.147)*Salt);
float twist=Salt*14.8;
float2 phase=float2(cos(twist),sin(twist));
float3 color=0;
float light=1;
int samples=clamp(int(4+travel*6),4,18);
float3 stride=delta*(cm/samples);
float stepLength=travel/samples;
float3 loc=start+stride*.5;
[loop] for(int i=0;i<samples;i++)
{
    float u=saturate(.5+.5*loc.x);
    float2 uv=float2(.29*u+.07*loc.y-time,.156*loc.z+.09*loc.y-.21*time);
    float3 noise=Texture2DSampleLevel(Flow,FlowSampler,uv+page,1.8).rgb;
    float2 wobble=(noise.rg-.5);
    float2 curl=float2(.39*loc.y-.25*u+.45*time,.31*loc.z+.25*u-.74*time);
    float3 detail=Texture2DSampleLevel(Flow,FlowSampler,page.yx+curl+.116*wobble,1.1).rgb;
    float2 yz=loc.yz+wobble*(.09+.35*u)+.084*(detail.rg-.5);
    float r=length(yz);
    float v=dot(yz,phase);
    float w=dot(yz,float2(-phase.y,phase.x));
    float tendril=(.6*noise.b+.3*detail.r+.55*detail.g-.725);
    // A narrow incandescent core tapers forward. A pair of shorter jets vent
    // sideways through the collar holes. Each new report has its own breaks.
    float tip=1-smoothstep(.16,.92,u);
    float bore=(.17+.16*sin(u*3.14159))*tip;
    float port=abs(v)-u*1.76;
    float spur=1-smoothstep(.043,.175,length(float2(port*.62,w)));
    spur*=smoothstep(.025,.105,u)*(1-smoothstep(.14,.38,u));
    float fire=smoothstep(-.087,.076,bore-r+tendril*(.18+.28*u));
    float hot=max(fire,spur*.91)*flash;
    float3 chroma=lerp(Hue.xyz*3.37,Hue.xyz*7.2+float3(2.9,2.0,1.57),smoothstep(.22,.93,hot)*(1-.76*u));
    float air=length(float3((u-.46)*1.87,yz*float2(.93,.85)));
    float opacity=smoothstep(.058,.59,.79-air+tendril*.81);
    float3 ash=lerp(float3(.093,.087,.094),float3(.37,.40,.43),saturate(noise.g*.8+.42*detail.r));
    float smoke=opacity*haze*(.16+.205*noise.g);
    float edge=(1-smoothstep(.83,.993,max(abs(loc.y),abs(loc.z))))*smoothstep(0,.07,u)*(1-smoothstep(.79,.996,u));
    float mass=hot*6.4+smoke;
    float a=1-exp2(-mass*stepLength*edge*1.443);
    color+=light*a*lerp(ash,chroma,hot*6.4/max(.0001,mass));
    light*=1-a;
    if(light<.006) break;
    loc+=stride;
}
return float4(color/max(.006,1-light),1-light);
""",[("Sight",ray),("Hit",pos),("Nearest",front),("Beyond",back),("Flow",atlas),
     ("Age",wind),("OriginCm",found),("ExtentCm",bound),("SightLine",forward),
     ("ForwardAxis",axis),("SideAxis",side),("Hue",tint),("Salt",offset)])
rgb=make("ComponentMask",-265,-478,r=True,g=True,b=True,a=False)
a=make("ComponentMask",-265,-238,r=False,g=False,b=False,a=True)
connect(burn,rgb,"")
connect(burn,a,"")
out(rgb,"EMISSIVE_COLOR")
out(a,"OPACITY")
lib.recompile_material(mat)
if not assets.save_loaded_asset(mat,only_if_is_dirty=False):
    raise RuntimeError("Could not save muzzle gas material")
ue.log("POWDER READY")
