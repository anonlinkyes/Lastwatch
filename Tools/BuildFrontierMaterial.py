"""Run in Unreal's PythonScript commandlet to recreate the project's surface material."""
import unreal as ue

asset_path = "/Game/Art/M_Frontier"
lib = ue.MaterialEditingLibrary
assets = ue.EditorAssetLibrary
if assets.does_asset_exist(asset_path):
    mat = assets.load_asset(asset_path)
    lib.delete_all_material_expressions(mat)
else:
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Frontier", "/Game/Art", ue.Material, ue.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes", True)
mat.set_editor_property("two_sided", True)

def make(kind, x, y, **fields):
    node = lib.create_material_expression(mat, getattr(ue, "MaterialExpression" + kind), x, y)
    for key, value in fields.items():
        node.set_editor_property(key, value)
    return node

def connect(a, b, socket, output=""):
    if not lib.connect_material_expressions(a, output, b, socket):
        raise RuntimeError("Pin failed " + socket)

def output(node, name):
    if not lib.connect_material_property(node, "", getattr(ue.MaterialProperty, "MP_" + name)):
        raise RuntimeError("Output failed " + name)

tint = make("VectorParameter", -1120, -560, parameter_name="Color", default_value=ue.LinearColor(1,1,1,1))
position = make("WorldPosition", -1120, -275)
uv = make("TextureCoordinate", -1120, -104)
vertex = make("VertexColor", -1120, 110)
surface = make("ScalarParameter", -1120, 373, parameter_name="Surface", default_value=0.0)
roughness = make("ScalarParameter", -330, 296, parameter_name="Roughness", default_value=0.78)
glow = make("ScalarParameter", -580, 560, parameter_name="Glow", default_value=0.0)
emission = make("Multiply", -220, 530)
code = """
// Flat areas are built from overlapping strokes of several sizes. The terrain
// uses world coordinates. Moving props take grain from their own UVs.
struct Pigment {
    float hash(float2 p) {
        float3 q = frac(p.xyx * float3(.1031,.11369,.13787));
        q += dot(q,q.yzx + 19.19);
        return frac((q.x+q.y)*q.z);
    }
    float value(float2 p) {
        float2 f=frac(p);
        float2 u=f*f*(3.0-2.0*f);
        float2 i=floor(p);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),u.x),
                    lerp(hash(i+float2(0,1)),hash(i+1),u.x),u.y);
    }
};
Pigment Brush;
float3 base = Tint.rgb * VColor.rgb;
float2 p = UVs * 2.4;
if (Kind>1.5) p = float2(Loc.x + Loc.z*.43, Loc.y + Loc.z*.74) * .01;
float2 d = float2(p.x*.94-p.y*.34,p.y*.94+p.x*.34);
float broad = Brush.value(d*1.45);
float patch = Brush.value(d*4.3 + broad);
float streak = Brush.value(float2(d.x*8.,d.y*29.) + patch*.72);
float grit = Brush.value(d*72.);
float fade = saturate(1.-length(fwidth(d))*6.);
float softness = saturate(1.-length(fwidth(d))*26.);
float mark = (broad-.5)*.29 + (patch-.5)*.28 + (streak-.5)*.24*fade + (grit-.5)*.22*softness;
if (Kind>.5 && Kind<1.5) {
    float g = p.y*40. + sin(p.x*4.+broad)*.84 + broad*4.;
    float rings = Brush.value(float2(p.x*2.,g));
    mark = (broad-.5)*.26 + (rings-.5)*.40*fade - pow(saturate(1.-rings),6.)*.44*fade + (grit-.5)*.13*softness;
}
if (Kind>1.5 && Kind<2.5) {
    float scrub = Brush.value(float2(d.x*17,d.y*32) + patch*.61);
    mark *= 1.52;
    mark += (scrub-.5)*.29*fade;
    mark += smoothstep(.66,.93,grit)*.27*softness;
}
if (Kind>2.5) mark *= .60;
float3 cool = float3(.88,.955,1.09);
float3 warm = float3(1.08,1.015,.93);
return saturate(base * (1.+mark) * lerp(cool,warm,broad));
"""
names = ["Tint","Loc","UVs","VColor","Kind"]
inputs = []
for key in names:
    inp = ue.CustomInput()
    inp.set_editor_property("input_name",key)
    inputs.append(inp)
brush = make("Custom", -560, -195, description="Broken pigment and grain", inputs=inputs,
             output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3, code=code)
for node,name in zip([tint,position,uv,vertex,surface],names):
    connect(node, brush, name)
connect(tint, emission, "A")
connect(glow, emission, "B")
output(brush, "BASE_COLOR")
output(roughness, "ROUGHNESS")
output(emission, "EMISSIVE_COLOR")
lib.recompile_material(mat)
if not assets.save_loaded_asset(mat, only_if_is_dirty=False):
    raise RuntimeError("Failed to save material")
ue.log("FRONTIER PAINT READY")
