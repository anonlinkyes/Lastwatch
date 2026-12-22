"""Rebuild the opening's animated fire and smoke from our existing 4K fields.
Run with UnrealEditor-Cmd -run=pythonscript. No downloads or external assets.
"""
import unreal as ue

assets=ue.EditorAssetLibrary
tools=ue.AssetToolsHelpers.get_asset_tools()
lib=ue.MaterialEditingLibrary
root="/Game/Art/Morning"
matname="M_FerryFires"
tex=assets.load_asset(root+"/T_Conjunction")
if not tex or assets.does_asset_exist(root+"/"+matname):
    raise RuntimeError("Missing cloud atlas or existing fire material. Never rewrite a live graph.")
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
wind=knob(-194,"WindTime")
found=point(-11,"StackCentre")
bound=point(199,"HalfSpan")
forward=point(413,"ViewAxis")
weather=knob(636,"Soot")
offset=knob(798,"Bank")
burn=custom(-660,-412,"Advected smoke and flame, clipped to opaque depth","4","""
// Hit is the outside face of a single-sided box. Limit the path to the
// first opaque pixel beyond it, including falling masonry and the palm.
float3 halfSize=max(float3(0.05,0.05,0.05),ExtentCm.xyz);
float3 entry=clamp((Hit.xyz-OriginCm.xyz)/halfSize,-0.99999,0.99999);
float3 walk=-normalize(Sight.xyz);
float3 rate=walk/halfSize;
float3 through=(1.-entry*sign(rate))/max(abs(rate),float3(.000001,.000001,.000001));
float depth=max(0.,(Beyond-Nearest)/max(.38,dot(walk,SightLine.xyz)));
float span=min(depth,min(through.x,min(through.y,through.z)));
float travel=length(rate)*span;
if (travel<.009) return float4(0,0,0,0);
float3 p=entry;
float soot=step(.5,Soot);
float drift=Bank*3.572;
float wind=T*(1.-.63*soot);
float2 offset=frac(float2(.411,.137)*drift);
float3 ink=0.;
float left=1.;
// The step length scales with the ray inside the box, keeping grazing
// angles inexpensive. Sample a moving 3D field instead of facing the eye.
int n=clamp(int(3.5+travel*8.0),4,21);
float3 advance=rate*(span/n);
float dt=travel/n;
p+=advance*.5;
[loop] for(int s=0;s<n;s++)
{
    float h=.5+.5*p.z;
    float2 r=p.xy;
    float2 flow=float2(.21*r.x+.134*r.y,.32*h-.228*wind-.063*r.y);
    float3 roll=Texture2DSampleLevel(Flow,FlowSampler,flow+offset,1.9).rgb;
    float2 bend=float2(roll.r-.5,roll.g-.55);
    float2 curl=float2(.141*r.y-.12*r.x,.172*h-.159*wind+.044*r.x);
    float3 eddy=Texture2DSampleLevel(Flow,FlowSampler,curl+offset.yx+.074*bend,1.4).rgb;
    r+=bend*(.22+h*.27);
    r.x+=h*(.18-.47*soot);
    r.y+=h*soot*sign(Bank)*-.38;
    float flick=dot(roll-.5,float3(.33,.19,.09))+dot(eddy-.5,float3(.39,.22,.12));
    float rim=length(r*float2(1.,.92));
    float gas=.98-.94*h-rim*.94+flick*1.12;
    // Hot narrow filaments peel away from a persistent yellow-white base.
    float heat=saturate(1.6*gas-.19*h+.17*eddy.g);
    float3 color=lerp(float3(1.4,.028,.006),float3(4.8,.68,.024),smoothstep(.04,.55,heat));
    color=lerp(color,float3(7.2,3.07,.50),smoothstep(.46,.92,heat));
    color+=float3(.48,.33,.18)*smoothstep(.86,.99,heat);
    float flame=smoothstep(-.045,.16,gas);
    float cloud=.27+.48*h+.30*soot-rim+flick*1.1;
    float ash=smoothstep(-.18,.21,cloud)*(.38+.92*roll.b);
    ash*=smoothstep(.15,.61,h+soot*.44)*(.72+1.5*soot);
    float3 smoke=lerp(float3(.139,.050,.037),float3(.024,.017,.030),saturate(h+soot*.16));
    smoke*=.79+eddy.b*.44;
    float edge=1.-smoothstep(.76,1.,max(abs(p.x),abs(p.y)));
    edge*=smoothstep(.0,.064,h)*(1.-smoothstep(.75,.996,h));
    float fire=flame*(1.-soot)*6.;
    float mass=fire+ash*2.1;
    float a=1.-exp2(-mass*dt*edge*1.44);
    ink+=left*a*lerp(smoke,color,fire/max(.001,mass));
    left*=1.-a;
    if(left<.009) break;
    p+=advance;
}
float cover=1.-left;
return float4(ink/max(.01,cover),cover);
""",[("Sight",ray),("Hit",pos),("Nearest",front),("Beyond",back),("Flow",atlas),
     ("T",wind),("OriginCm",found),("ExtentCm",bound),("SightLine",forward),
     ("Soot",weather),("Bank",offset)])
rgb=make("ComponentMask",-265,-478,r=True,g=True,b=True,a=False)
a=make("ComponentMask",-265,-238,r=False,g=False,b=False,a=True)
connect(burn,rgb,"")
connect(burn,a,"")
out(rgb,"EMISSIVE_COLOR")
out(a,"OPACITY")
lib.recompile_material(mat)
if not assets.save_loaded_asset(mat,only_if_is_dirty=False):
    raise RuntimeError("Could not save fire material")
ue.log("FERRY FIRE MATERIAL READY")
