"""Verify the actual LW02 secondary performances before importing into UE.

Run after OtherGrips.py with Blender --background --factory-startup. Compare
the written transforms with the authored targets, including animation seams,
elbow visibility, arm lengths and physical wrist angles.
"""
import json
import math
from pathlib import Path
import struct
import sys

import bpy
from mathutils import Matrix, Quaternion, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Arms
from OtherGrips import Grip, OUT, frame


def number(raw):
    return struct.unpack('<i', raw.read(4))[0]


def transform(raw):
    values = struct.unpack('<10f', raw.read(40))
    if not all(map(math.isfinite, values)) or max(abs(s-1.) for s in values[-3:]) > .001:
        raise ValueError('Unexpected transform or scale in unscaled glove rig')
    x,y,z,w = values[3:7]
    return Matrix.LocRotScale(Vector(values[:3]), Quaternion((w,x,y,z)).normalized(), None)


def poses(path, bones, count):
    with path.open('rb') as raw:
        assert raw.read(4) == b'LW02' and number(raw) == len(bones), path
        parents = {}
        for bone in bones:
            key = raw.read(raw.read(1)[0]).decode('ascii')
            parent = number(raw)
            assert key == bone.name and parent == (bones.index(bone.parent) if bone.parent else -1)
            parents[key] = bones[parent].name if parent >= 0 else ''
            rest = transform(raw)
            if bone.parent:
                rest = bone.parent.matrix_local @ rest
            assert (rest.translation-bone.head_local).length < .001
        assert number(raw) == count, path
        for i in range(count):
            world = {}
            for key, parent in parents.items():
                local = transform(raw)
                world[key] = world[parent] @ local if parent else local
            yield world
        assert not raw.read(1), path


def sleeve(skin, side):
    """Bound each rigid sleeve with a capsule and retain its actual hem."""
    group = skin.vertex_groups['forearm_'+side].index
    axis = (Arms.ELBOW[side]-Arms.WRIST[side]).normalized()
    verts = [v.co.copy() for v in skin.data.vertices if any(
        g.group==group and g.weight>.99 for g in v.groups)]
    wrist = Arms.WRIST[side]
    depths = [(v-wrist).dot(axis) for v in verts]
    radius = max((v-wrist-d*axis).length for v,d in zip(verts,depths))
    lo, hi = min(depths), max(depths)
    hem = [v for v,d in zip(verts,depths) if d>hi-.8]
    return hem, wrist+axis*lo, wrist+axis*hi, radius


def proximity(a, b, sight=False):
    """Distance of a segment to the eye or the forward half of the sight line."""
    axis = b-a
    point = a.copy()
    if sight:
        point.x = axis.x = 0.
    t = min(1.,max(0.,-point.dot(axis)/max(1e-8,axis.length_squared)))
    if sight and a.x+t*(b.x-a.x)<0.:
        # The unconstrained closest point lies behind the player. The
        # closest point on the sight ray must then be its origin.
        return proximity(a,b)
    return (point+t*axis).length


def check():
    data = json.loads((OUT/'OtherReferences.json').read_text())
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig = Arms.build()
    bones = list(rig.data.bones)
    skin = next(o for o in rig.children_recursive if o.type=='MESH')
    local = {b.name:b.matrix_local.inverted() for b in bones}
    coats = {s:sleeve(skin,s) for s in 'lr'}
    # A wider and taller frustum than the normal 88 degree 16:9 view.
    h = math.tan(math.radians(48.))
    planes = [Vector(v).normalized() for v in (
        (-h,1,0),(-h,-1,0),(-.594*h,0,1),(-.594*h,0,-1))]
    peak = {}
    def measure(label, value, clip, at):
        peak[label] = max(peak.get(label, (-1e6,)), (value,clip,at))

    frames = total = 0
    for idx in range(1,16):
        grip = Grip(idx,data[str(idx)])
        for clip in grip.clips:
            total += 1
            label = f'W{idx:02d}{clip}'
            rows = grip.rows(clip)
            if clip=='Sprint':
                rows = rows[:-1]+rows[:1]
            stream = poses(OUT/(label+'.lwpose'),bones,len(rows))
            previous = None
            for f,actual in enumerate(stream):
                row = rows[f]
                expected = grip.pose(clip,f/(len(rows)-1),row)
                prop = frame(row,'Grip')
                if f==0:
                    start = actual
                for bone in bones:
                    key = bone.name
                    delta = actual[key] @ local[key]
                    tip = delta @ bone.tail_local
                    error = (tip-expected[key] @ bone.tail_local).length
                    measure('bone error mm',10.*error,label,f)
                    if f==len(rows)-1 and clip=='Sprint':
                        first = start[key] @ local[key] @ bone.tail_local
                        measure('sprint seam mm',10.*(tip-first).length,label,f)
                for side in 'lr':
                    hand = 'hand_'+side
                    arm = 'forearm_'+side
                    wrist = actual[hand].translation
                    aim = wrist-actual[arm].translation
                    mcp = sum((actual[d+'_01_'+side].translation for d in Arms.ORDER),Vector())*.25
                    measure('wrist bend deg',math.degrees(aim.angle(mcp-wrist)),label,f)
                    if previous:
                        for key in (hand,arm):
                            q = actual[key].to_quaternion()
                            d = q.rotation_difference(previous[key].to_quaternion())
                            measure('angular step deg',math.degrees(min(d.angle,math.tau-d.angle)),label,f)
                    garment = prop @ actual[arm] @ local[arm]
                    ring, lo, hi, radius = coats[side]
                    rim = [garment @ p for p in ring]
                    outside = max(min(n.dot(p) for p in rim) for n in planes)
                    measure('hem intrusion cm',-outside,label,f)
                    # A hidden hem alone cannot catch a sleeve sweeping over
                    # the lens or a raised elbow obscuring a melee contact.
                    a,b = garment @ lo, garment @ hi
                    measure('eye intrusion cm',radius-proximity(a,b),label,f)
                    if grip.tool and clip=='Fire':
                        measure('strike sight intrusion cm',radius-proximity(a,b,True),label,f)
                previous = actual
                frames += 1
    print(f'OtherGrips verified {total} clips, {frames} samples')
    for metric,(value,clip,f) in peak.items():
        print(f'{metric}: {value:.5f} at {clip}/{f}')
    assert total==116 and frames>8000
    assert peak['bone error mm'][0] < .05
    assert peak['sprint seam mm'][0] < .01
    assert peak['wrist bend deg'][0] < 52.
    assert peak['angular step deg'][0] < 18.
    assert peak['hem intrusion cm'][0] < 0.
    assert peak['eye intrusion cm'][0] < 0.
    assert peak['strike sight intrusion cm'][0] < 0.


if __name__=='__main__':
    check()
