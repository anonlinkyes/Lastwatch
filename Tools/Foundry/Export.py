"""Centimetre, X-forward exchange between Blender and Lastwatch's editor baker.
Run from the project root with Blender 4.5 in background mode. No add-ons.
The middle files go in Saved. Only cooked UE objects ship.
"""
from pathlib import Path
import json
import math
import re
import struct
import sys
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Arms
import Rifle

OUT = Path.cwd() / 'Saved' / 'Foundry'
OUT.mkdir(parents=True, exist_ok=True)
CLIPS = {'Rest':1, 'Reload':240, 'Fire':30, 'Sprint':60,
         'Aim':36, 'Inspect':180, 'Cast':30, 'Draw':40}
RIFLE = ('Body', 'Pack', 'Bolt', 'Loop', 'Trigger')


def matrix(f, m):
    p, q, s = m.decompose()
    vals = (*p, q.x, q.y, q.z, q.w, *s)
    if not all(map(math.isfinite, vals)) or min(s) < .05 or max(s) > 4:
        raise ValueError('Invalid bone transform %r' % (vals,))
    f.write(struct.pack('<10f', *vals))


def string(f, s):
    b = s.encode('ascii')
    assert 0 < len(b) <= 63
    f.write(struct.pack('<B', len(b)) + b)


def header(f, bones):
    f.write(struct.pack('<4sI', b'LW02', len(bones)))
    for i, bone in enumerate(bones):
        string(f, bone.name)
        parent = bones.index(bone.parent) if bone.parent else -1
        assert -1 <= parent < i
        f.write(struct.pack('<i', parent))
        local = bone.matrix_local
        if parent >= 0:
            local = bones[parent].matrix_local.inverted() @ local
        matrix(f, local)


def local_ao(vertices, tris, length, count):
    """Small contact shadows locked to the material, not the world."""
    if not count:
        return [1.] * len(vertices)
    pts = [v[0] for v in vertices]
    bvh = BVHTree.FromPolygons(pts, [t[0] for t in tris], all_triangles=True)
    samples = []
    for i in range(count):
        theta = i * 2.399963
        r = math.sqrt((i + .5) / count)
        samples.append((r*math.cos(theta), r*math.sin(theta), math.sqrt(1.-r*r)))
    values = []
    for co, n, _ in vertices:
        x = n.orthogonal().normalized()
        y = n.cross(x)
        origin = co + n*.012
        occ = 0.
        for a, b, c in samples:
            hit = bvh.ray_cast(origin, x*a + y*b + n*c, length)[3]
            if hit is not None:
                occ += 1. - math.sqrt(hit/length)
        values.append(max(.49, 1.-.69*occ/count))
    return values


def write_model(name, objects, bones, rays):
    mats = {}
    vertices, tris = [], []
    bone_ids = {b.name:i for i, b in enumerate(bones)}
    graph = bpy.context.evaluated_depsgraph_get()
    for obj in objects:
        ob = obj.evaluated_get(graph)
        m = ob.to_mesh(preserve_all_data_layers=True, depsgraph=graph)
        try:
            m.calc_loop_triangles()
            M = ob.matrix_world
            N = M.to_3x3().inverted().transposed()
            first = len(vertices)
            groups = {g.index:bone_ids[g.name] for g in obj.vertex_groups if g.name in bone_ids}
            for v in m.vertices:
                weights = [(groups[g.group], g.weight) for g in v.groups if g.group in groups and g.weight > 1.e-6]
                if bones:
                    assert 1 <= len(weights) <= 4 and abs(sum(w for i, w in weights)-1.) < .002, (obj.name, v.index, weights)
                vertices.append((M @ v.co, (N @ v.normal).normalized(), weights))
            normals = m.corner_normals
            uv = m.uv_layers.active
            for tri in m.loop_triangles:
                color = m.materials[tri.material_index].name.upper()
                if not re.fullmatch('[0-9A-F]{6}', color):
                    raise ValueError('Bad material slot '+color)
                ids = tuple(first+i for i in tri.vertices)
                a,b,c = [vertices[i][0] for i in ids]
                face = (b-a).cross(c-a)
                if face.length_squared < 1.e-14:
                    continue
                axis = max(range(3), key=lambda i:abs(face[i]))
                corners = []
                for j, loop in enumerate(tri.loops):
                    p = vertices[ids[j]][0]
                    if uv:
                        u, v = uv.data[loop].uv
                    else:
                        # Box projection for grime and milling marks on rigid assets.
                        u = p[1 if axis == 0 else 0] / 21.
                        v = p[1 if axis == 2 else 2] / 21.
                    n = (N @ normals[loop].vector).normalized()
                    if n.length < .99:
                        n = face.normalized()
                    corners.append((*n, u, v))
                tris.append((ids, mats.setdefault(color, len(mats)), corners, M.to_3x3().determinant() > 0))
        finally:
            ob.to_mesh_clear()
    assert vertices and tris and len(mats) < 128
    ao = local_ao(vertices, tris, 1.7 if bones else 2.2, rays)
    dst = OUT / (name+'.lwmesh')
    with dst.with_suffix('.tmp').open('wb') as f:
        header(f, bones)
        f.write(struct.pack('<III',len(mats),len(vertices),len(tris)))
        for color in mats:
            string(f,color)
        for i,(p,_,weights) in enumerate(vertices):
            f.write(struct.pack('<4fB', *p, ao[i], len(weights)))
            for index,w in weights:
                f.write(struct.pack('<Bf', index, w))
        for ids, material, corners, positive in tris:
            f.write(struct.pack('<B', material))
            # Right-handed Blender loops to Unreal's winding. No axis conversion.
            for j in ((0,2,1) if positive else (0,1,2)):
                f.write(struct.pack('<I5f', ids[j], *corners[j]))
    dst.with_suffix('.tmp').replace(dst)
    print('FOUNDRY', name, len(vertices),'vertices',len(tris),'triangles',len(mats),'materials',len(bones),'bones')


def write_poses(rig, bones, actions, clips=None, prefix=''):
    scene = bpy.context.scene
    if rig.animation_data is None:
        rig.animation_data_create()
    if clips is None:
        clips = CLIPS
    assert len(actions) >= len(clips)
    for name, span in clips.items():
        action = actions[name]
        action.use_fake_user = True
        rig.animation_data.action = action
        if len(action.slots) == 1:
            rig.animation_data.action_slot = action.slots[0]
        dst = OUT / (prefix+name+'.lwpose')
        peak = 0
        with dst.with_suffix('.tmp').open('wb') as f:
            header(f, bones)
            f.write(struct.pack('<I',span+1))
            for frame in range(span+1):
                scene.frame_set(frame)
                for bone in bones:
                    pb = rig.pose.bones[bone.name]
                    local = pb.parent.matrix.inverted() @ pb.matrix if pb.parent else pb.matrix
                    matrix(f, local)
                    peak = max(peak,(pb.head - bone.head_local).length)
        if name != 'Rest' and peak < .001:
            raise ValueError('Empty motion clip '+name)
        dst.with_suffix('.tmp').replace(dst)
        print('FOUNDRY', name, span+1, 'samples, peak cm', round(peak,3))


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    rig=Arms.build()
    parts=Rifle.build()
    rig.data.pose_position='REST'
    bpy.context.view_layer.update()
    bones = list(rig.data.bones)
    assert len(bones)>=35 and len([b for b in bones if not b.parent])==1
    rays = 0 if '--quick' in sys.argv else 32
    write_model('Arms', [o for o in rig.children_recursive if o.type=='MESH'], bones, rays)
    for group in RIFLE:
        write_model(group, parts[group], [], rays)
    if '--models-only' in sys.argv:
        return
    rig.data.pose_position='POSE'
    import Motion
    samples=json.loads((OUT/'References.json').read_text())
    actions=Motion.build(rig, parts, samples)
    write_poses(rig,bones,actions)
    Motion.preview(rig,parts,samples,actions,action='Reload')
    scene.frame_set(0)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'MercyFirstPerson.blend'),compress=True)


if __name__ == '__main__':
    build()
