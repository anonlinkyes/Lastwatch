"""Check the baked Icehouse reload against the moving cylinder and six rims.

Run from the project root in Blender 4.5 after OtherGrips.py. The test uses
the exported full set of cartridge envelopes, even when the game hides spent
rounds. Distances are sampled at glove vertices in the uncompressed action.
Use the packaged reload study to review playback and the player's sight line.
"""
import json
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Arms
from OtherCheck import poses
from OtherGrips import OUT, frame


def clearances(points, transform, parts):
    """Signed distance in mm to the nearest capped cylinder in part space."""
    inverse = np.asarray(transform.inverted())
    x,y,z = (points @ inverse[:3,:3].T + inverse[:3,3]).T
    gap = np.full(len(points), np.inf)
    for kind,cx,cy,cz,w,d,length,_,yaw,pitch,roll,_ in parts:
        if kind!=3 or w!=d or (yaw,pitch,roll)!=(0.,90.,0.):
            raise ValueError('Expected a round brush along the bore')
        # Discard only points outside both contact and measurement range.
        axial = np.abs(x-cx)-length*.5
        near = np.flatnonzero(axial<.5)
        a = axial[near]
        r = np.hypot(y[near]-cy,z[near]-cz)-w*.5
        signed = np.minimum(0.,np.maximum(a,r))+np.hypot(np.maximum(a,0.),np.maximum(r,0.))
        gap[near] = np.minimum(gap[near],signed*10.)
    return gap


def check():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig = Arms.build()
    skin, = (o for o in rig.children_recursive if o.type=='MESH')
    bones = list(rig.data.bones)
    vertices = skin.data.vertices
    labels = np.array([skin.vertex_groups[max(v.groups,key=lambda g:g.weight).group].name
                       for v in vertices])
    pads = [np.flatnonzero(labels==name+'_03_l') for name in ('thumb','index','middle','ring')]
    faces = np.array([tuple(f.vertices) for f in skin.data.loop_triangles])
    triangles = []
    for side in ('_l','_r'):
        one_hand = faces[np.char.endswith(labels[faces[:,0]],side)]
        ids,remap = np.unique(one_hand.reshape(-1),return_inverse=True)
        triangles.append((ids,remap.reshape(-1,3).tolist()))
    # Accumulate the same rest-to-pose transforms and linear skin weights
    # as the exported glove. No source action curves are sampled here.
    rest = np.array([(*v.co,1.) for v in vertices])
    weighted = []
    influences = [[] for _ in skin.vertex_groups]
    for v in vertices:
        for g in v.groups:
            influences[g.group].append((v.index,g.weight))
    for group,entries in zip(skin.vertex_groups,influences):
        if entries:
            indices,weights = zip(*entries)
            indices = np.array(indices)
            weighted.append((group.name,rig.data.bones[group.name].matrix_local.inverted(),
                             indices,rest[indices]*np.array(weights)[:,None]))

    gun = json.loads((OUT/'OtherReferences.json').read_text())['5']
    rows = gun['Reload']
    if len(rows)!=241 or not gun['pack'] or not gun['bolt']:
        raise ValueError('Missing Icehouse geometry or motion')
    minimum = {'Pack':np.inf,'Bolt':np.inf}
    worst_gap = 0.
    grip_start = {}
    slip = 0.
    stream = poses(OUT/'W05Reload.lwpose',bones,len(rows))
    for i, pose in enumerate(stream):
        points = np.zeros((len(vertices),3))
        for name, inverse, indices, coords in weighted:
            points[indices] += coords @ np.asarray(pose[name] @ inverse)[:3].T
        for part in minimum:
            distances = clearances(points,frame(rows[i],part),gun[part.lower()])
            minimum[part] = min(minimum[part],distances.min())
            if part=='Pack' and 47<=i<=144:
                # Oppose the thumb with at least two fingertips through the
                # exchange. A hand floating clear could pass a collision test.
                thumb,*fingers = (distances[pad].min() for pad in pads)
                worst_gap = max(worst_gap,thumb,sorted(fingers)[1])
        # Once the carrier is free, neither glove nor load should swim
        # relative to the other as they dip below the camera and return.
        if 67<=i<=126:
            carrier = frame(rows[i],'Pack').inverted()
            for bone in ('hand_l','thumb_03_l','index_03_l','middle_03_l'):
                position = carrier @ pose[bone].translation
                start = grip_start.setdefault(bone,position)
                slip = max(slip,10.*(position-start).length)
        left,right = (BVHTree.FromPolygons(points[ids].tolist(),group,all_triangles=True)
                      for ids,group in triangles)
        if left.overlap(right):
            raise ValueError(f'Gloves intersect at reload frame {i}')
    print(f'Icehouse {len(rows)} poses, carrier {minimum["Pack"]:.3f} mm, '
          f'cylinder {minimum["Bolt"]:.3f} mm minimum clearance, '
          f'largest opposition gap {worst_gap:.3f} mm, slip {slip:.3f} mm')
    if min(minimum.values())<0. or worst_gap>2.5 or slip>.1:
        raise ValueError('Icehouse lost contact or crossed a moving part')


if __name__=='__main__':
    check()
