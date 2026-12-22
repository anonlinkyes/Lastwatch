"""Build original two-sky material. All cloud and starlight fields use MaterialLab's 4K bake."""
import os
import unreal as ue

assets = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
root = "/Game/Art/Morning"
lib = ue.MaterialEditingLibrary
base = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Build", "ArtSource")
assets.make_directory(root)

name="T_Conjunction"
path=root+"/"+name
import_atlas=not assets.does_asset_exist(path)
if import_atlas:
    task=ue.AssetImportTask()
    for k,v in {"filename":os.path.join(base,name+".tga"),"destination_path":root,
                "destination_name":name,"automated":True,"replace_existing":False,"save":False}.items():
        task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
tex=assets.load_asset(path)
if not tex:
    raise RuntimeError("Missing sky fields")
if import_atlas:
    tex.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property("srgb",False)
    tex.set_editor_property("lod_bias",0)
    tex.set_editor_property("max_texture_size",4096)
    tex.set_editor_property("never_stream",True)
    if not assets.save_loaded_asset(tex,only_if_is_dirty=False):
        raise RuntimeError("Could not save "+path)
ue.log("HORIZON ATLAS "+str(tex.blueprint_get_size_x())+" x "+str(tex.blueprint_get_size_y()))
matname="M_MercySkyOvercast"
# The running game's class defaults root references to the previous sky.
# Never delete a live material graph from its own authoring commandlet.
if assets.does_asset_exist(root+"/"+matname):
    raise RuntimeError("Sky already baked. Choose a new material name for a revised sky.")
mat=tools.create_asset(matname,root,ue.Material,ue.MaterialFactoryNew())
mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("is_sky",True)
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


ray=make("CameraVectorWS",-1330,-530)
atlas=make("TextureObjectParameter",-1330,-295,parameter_name="Field",texture=tex,
           sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
time=make("ScalarParameter",-1330,-70,parameter_name="WindTime",default_value=0.)
night=make("ScalarParameter",-1330,125,parameter_name="Night",default_value=0.)
storm=make("ScalarParameter",-1330,330,parameter_name="Cover",default_value=.28)
hues=make("VectorParameter",-1330,530,parameter_name="SkyTint",default_value=ue.LinearColor(1,1,1,1))
flash=make("ScalarParameter",-1330,750,parameter_name="VeilLight",default_value=0.)
moon=make("ScalarParameter",-1330,920,parameter_name="Ferry",default_value=0.)
bells=make("ScalarParameter",-1330,1090,parameter_name="Bells",default_value=0.)
basin=make("ScalarParameter",-1330,1260,parameter_name="Basin",default_value=0.)
sky=custom(-420,-225,"The two firmaments","3","""
// Sky sphere geometry is independent of the player's view. Every watcher
// sees the same high clouds pass the terrain at the same in-world time.
float3 ray=normalize(-EyeDir);
float h=max(0.,ray.z);
float night=saturate(Dusk);
float gold=4.*night*(1.-night);
float2 wind=float2(-.0023,.00066)*Elapsed;
float2 shell=ray.xy/(h+.084);
float2 uv=shell*float2(.084,.074)+wind+float2(.23,.62);
float4 lower=Texture2DSample(Clouds,CloudsSampler,uv);
float4 upper=Texture2DSample(Clouds,CloudsSampler,uv*.51+wind*.48+float2(.25,.1));
float4 peak=Texture2DSample(Clouds,CloudsSampler,uv+float2(.005,.0022));
float4 scud=Texture2DSample(Clouds,CloudsSampler,uv*1.49-wind*.32+float2(.53,.83));
float2 starchart=ray.xy*(.40/(.86+h));
float4 stars=Texture2DSample(Clouds,CloudsSampler,starchart);
float mist=smoothstep(.008,.20,h);
float clear=saturate(1.-Rain);
// Optical depth of the low mist varies with the four valleys. Above
// the tree line it falls off quickly into the blue reflected in the river.
float cold=saturate(1.-abs(Place-1.));
float rust=saturate(1.-abs(Place-2.));
float salt=saturate(1.-abs(Place-3.));
float3 distanceTint=float3(.97,1.15,1.32)+cold*float3(-.15,.08,.25)+rust*float3(.42,-.12,-.46)
                  +salt*float3(-.23,.18,.09);
float3 zenith=float3(.035,.207,.413)+salt*float3(-.009,.137,.059)+rust*float3(.068,.064,.035)
               +cold*float3(.024,.064,.121);
float3 air=lerp(distanceTint,zenith,1.-exp2(-7.35*h));
air*=lerp(1.,.65,smoothstep(.12,.91,h));
air=lerp(air,float3(.41,.55,.66)*(1.18-.57*h),Rain*.62);
float strip=exp(-abs(h-.112)*4.65);
air=lerp(air,air*.35+float3(1.41,.34,.098)*strip,gold*.79);
float3 dark=lerp(float3(.065,.098,.189),float3(.004,.009,.035),smoothstep(0.,.58,h));
dark+=float3(.119,.036,.055)*strip*(.62+.26*rust-.23*cold);
float3 sky=lerp(air,dark,night)*(1.-.51*Rain);
// Match the world-space key direction at each phase of the watch.
float altitude=radians(31.-8.*night-15.*gold);
float azimuth=radians(56.+80.*night);
float3 sunDir=float3(-cos(altitude)*cos(azimuth),-cos(altitude)*sin(azimuth),sin(altitude));
float sun=max(0.,dot(sunDir,ray));
float glare=.092*pow(sun,9.)+.36*pow(sun,81.)+.52*pow(sun,264.);
sky+=float3(1.,.836,.57)*(glare+6.*smoothstep(.99917,.9993,sun))*(1.-night);
// A double occultation over the approach to Mercy. The station clock's
// broken dial repeats the offset of these two discs.
float3 axis=normalize(float3(.97,-.19,.30));
float3 mate=normalize(axis+float3(.036,.074,.028));
float da=length(axis-ray);
float db=length(mate-ray);
float width=clamp(fwidth(da),.00018,.003);
float facing=1.-smoothstep(.073-width,.073+width,da);
float veil=1.-smoothstep(.061-width,.061+width,db);
float rim=exp(-abs(da-.073)*435.);
float seam=exp(-abs(db-.061)*590.);
float3 heat=float3(1.,.522,.167);
float3 frost=float3(.147,1.,.813);
// The five streaks across the high sky are remnants of the ferry fire.
// They move much more slowly than the weather below. Keep their brighter
// eastern knot behind the moons, well above the near silhouettes.
float3 auroraMix=lerp(float3(.43,.126,.55),frost,saturate((stars.g-.33)*3.2));
float arch=ray.z-.361+.046*ray.x-.159*ray.y+.052*sin(ray.y*5.+Elapsed*.019);
float sheet=arch+(stars.g-.44)*.132+.013*sin(Elapsed*.026+ray.y*8.);
float stream=exp(-abs(sheet)*10.)*(.16+.84*stars.b);
float striae=pow(saturate(1.-abs(frac(sheet*25.+stars.g*.42)-.5)*2.),4.);
float flare=saturate(.5+.55*sin(Elapsed*.043+ray.y*7.6)+.36*(stars.g-.45));
float curtain=stream*(.81+.41*striae)*(.25+.75*flare)*(.41+.61*stars.r);
// A thin green comb bends under the upper violet curtain. Individual
// striations follow the helix rather than sitting still while clouds turn.
float fold=ray.y*.65+.12*sin(ray.x*5.+.012*Elapsed)+.14*stars.g;
float ordinate=sheet-.06+.038*sin(fold*13.+Elapsed*.03);
float needle=pow(saturate(.5+.5*cos(233.*fold+3.1*stars.r+ordinate*2.)),4.);
float ravel=exp(-abs(ordinate)*17.)*(.11+.38*needle)*(.16+.87*stars.b);
sky+=lerp(frost,auroraMix,smoothstep(-.09,.08,ordinate))*ravel*(.44+.15*Chimes+.18*cold)
    *smoothstep(.33,.99,night)*mist*(.9-.58*Rain);
sky+=(auroraMix*curtain*(.38+.078*Chimes)+stars.a*stars.a*float3(2.35,2.85,3.6))*mist*night;
// One broken arc closes around the pair for each relic carried home.
// At the new settlement they appear again as the relays are lit.
float3 east=normalize(cross(float3(0.,0.,1.),axis));
float3 highAxis=cross(axis,east);
float2 local=float2(dot(ray,east),dot(ray,highAxis));
float2 orbit=local-float2(.035,.012);
float2 turn=float2(.951*orbit.x+.309*orbit.y,.951*orbit.y-.309*orbit.x);
float bend=length(float2(turn.x,turn.y*1.84));
float front=smoothstep(.68,.92,dot(axis,ray));
float3 miss=abs(bend-float3(.204,.241,.29));
float3 arc=exp(-miss*float3(275.,392.,305.))+.172*exp(-miss*66.);
float3 show=saturate(Chimes-float3(0.,1.,2.));
float3 tail=dot(arc*show,float3(.27,.42,.35))*lerp(heat,frost,saturate(.55+3.*turn.x));
float worn=smoothstep(.28,.59,stars.g+.14*sin(93.*turn.x+11.*stars.r));
sky+=tail*(.13+.87*worn)*front*mist*(.096+.44*gold+.83*night);
// Hand-banded light and a cool, shaded limb. Local detail comes from
// a tighter sample of the same original cloud-and-stars bake.
float4 mineral=Texture2DSample(Clouds,CloudsSampler,local*1.83+float2(.51,.16));
float coat=saturate((mineral.r-.12)*1.4);
float2 disk=local/.073;
float depth=sqrt(saturate(1.-dot(disk,disk)));
float facet=saturate(.26+dot(float3(disk,depth),float3(-.72,.51,.46)));
float stripes=.49+.36*sin((disk.y+.29*disk.x+.102*mineral.g)*22.+2.36*coat);
float3 pale=lerp(float3(.19,.137,.22),float3(1.22,.82,.47),facet);
pale*=.60+.414*coat+.22*mineral.b+.145*stripes;
pale+=frost*.31*pow(1.-depth,3.);
float eclipse=saturate(.379+.78*night+.28*gold);
sky+=eclipse*(heat*.217*exp(-9.*da)+frost*.244*exp(-13.*db));
sky=lerp(sky,pale,facing*eclipse);
float3 shadow=float3(.014,.031,.074)+.023*mineral.g+frost*.13*exp(-abs(db-.061)*112.);
sky=lerp(sky,shadow,veil*eclipse*.987);
sky+=(heat*rim*(1.-veil)+frost*seam*(1.19+facing))*eclipse;
// Eroded tiers with a warm stroke on the light-facing lip. Thin cirrus
// crossing the discs is deliberately on a separate, slower current.
float cumulus=.68*lower.r+.20*lower.g+.12*lower.b;
float edge=.68*peak.r+.20*peak.g+.12*peak.b;
float high=smoothstep(.52,.766,upper.r+.17*upper.g);
float elevation=cumulus+.113*upper.r+.043*(scud.b-.5);
float cover=smoothstep(.571-Rain*.287,.673-Rain*.248,elevation)*mist;
float fringe=saturate(.55+.74*scud.g-1.08*lower.b);
float4 lightward=Texture2DSample(Clouds,CloudsSampler,uv+.022*sunDir.xy);
float bulge=.6*lightward.r+.26*lightward.g+.14*lightward.b;
float filaments=pow(abs(lower.b-lower.g),.8)*scud.r;
float lee=saturate(.43+(cumulus-bulge)*2.72+.29*(peak.b-fringe)+.26*sun);
float shape=saturate(.5+(edge-cumulus)*9.+(lower.b-.52)*.52);
float scallop=floor(shape*6.+.62)*.166667;
float band=lerp(shape,scallop,.25);
float3 shade=lerp(float3(.204,.335,.524),float3(.024,.031,.072),night);
float3 cream=lerp(float3(1.42,1.28,1.105),float3(.172,.182,.295),night);
cream+=heat*gold*.84;
float3 vapour=lerp(shade,cream,saturate(.47*band+.64*lee+.32*filaments));
vapour*=1.-Rain*.47;
float lip=pow(1.-abs(2.*cover-1.),2.);
vapour+=lip*(.22+.88*lee)*float3(.38,.237,.083)*(1.-.91*night);
vapour+=pow(sun,32.)*(1.-night)*(.19+.63*lip)*float3(1.,.70,.54);
// High broken mares' tails run across the lower current.
float2 brushUV=uv*float2(.62,1.93)+float2(.26,.37)+float2(.005,.15)*upper.g;
float stroke=Texture2DSample(Clouds,CloudsSampler,brushUV).b;
float cirrus=smoothstep(.18,.72,stroke+.12*stars.r)*high;
sky=lerp(sky,cream,(.134*high+.32*cirrus)*mist);
sky=lerp(sky,vapour,cover*(.84+.13*Rain));
sky+=float3(.17,.10,.059)*(.27+.73*gold)*strip*exp(-4.*h)*clear*(1.-night);
// Rain is the Cover parameter. Real rain fronts begin at .96, well above
// the mist, ferry and dust settings. A high continuous stratus sheet sits
// behind the textured lower scud. Obscure the solar disc, conjunction and
// stars even in cloud troughs. Retain the flash within the deck below.
float bank=smoothstep(.755,.96,Rain);
float thunder=smoothstep(.96,1.,Rain);
float broad=saturate(.64*upper.r+.29*upper.g+.07*lower.b);
float strata=smoothstep(.21,.77,broad+.19*(cumulus-.5));
float relief=saturate(.49*band+.32*lee+.24*filaments+.13*(scud.b-.5));
float deckLight=saturate(.19+.58*relief+.23*(1.-strata));
float3 slate=lerp(float3(.145,.183,.232),float3(.027,.035,.068),night);
float3 pearl=lerp(float3(.89,.932,.952),float3(.134,.149,.221),night);
float3 ceiling=lerp(slate,pearl,deckLight);
ceiling*=1.-.28*thunder-.12*smoothstep(.03,.9,h);
ceiling+=float3(.49,.37,.25)*(.24*gold+.086*(1.-night))*pow(sun,5.)*(1.-.87*thunder);
float3 wetHaze=lerp(float3(.605,.686,.754),float3(.092,.107,.164),night);
wetHaze*=1.-.25*thunder;
ceiling=lerp(wetHaze,ceiling,smoothstep(.009,.158,h));
ceiling+=float3(.135,.061,.035)*gold*strip*(1.-.84*thunder);
sky=lerp(sky,ceiling,bank);
sky+=Flare*float3(.105,.121,.21)*(.19+.57*upper.r);
sky=lerp(sky,float3(.205,.055,.066)+sky*.55,Fall*.54);
return max(.0003,sky*Palette.rgb);
""",[("EyeDir",ray),("Clouds",atlas),("Elapsed",time),("Dusk",night),
      ("Rain",storm),("Palette",hues),("Flare",flash),("Fall",moon),("Chimes",bells),("Place",basin)])
out(sky,"EMISSIVE_COLOR")
lib.recompile_material(mat)
if not assets.save_loaded_asset(mat,only_if_is_dirty=False):
    raise RuntimeError("Could not save horizon")
ue.log("HORIZON MATERIAL READY")
