"""Offline contact regression for the four working keepers.

Run in Blender 4.5 with --background --factory-startup --disable-autoexec
--python-exit-code 1 --python Tools/Foundry/KeeperMotionContact.py

This checks the evaluated, deforming Blender meshes. The net and knife
grips permit slight pressure on the correct hand. Signed nearest distances
at vertices of crossing triangles estimate pressure, not exact depth
between surfaces. Compressed gameplay poses still need a capture pass.
"""
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
import Keepers
import KeeperMotion


class Part:
    def __init__(self, names, faces, *prefixes):
        self.ids = np.flatnonzero([name.startswith(prefixes) for name in names])
        remap = np.full(len(names), -1, dtype=np.int32)
        remap[self.ids] = np.arange(len(self.ids))
        local = remap[faces]
        self.faces = local[local.min(axis=1) >= 0]
        self.groups = names[self.ids]
        if not len(self.faces):
            raise ValueError(f'Missing mesh for {prefixes}')

    def at(self, points):
        self.points = points[self.ids]
        self.tree = BVHTree.FromPolygons(self.points, self.faces, all_triangles=True)
        return self

    def pressure(self, prop, allowed, label):
        hits = self.tree.overlap(prop.tree)
        if not hits:
            return 0.
        pressure = 0.
        for i in np.unique(self.faces[[f for f,_ in hits]]):
            bone = self.groups[i]
            if bone[:-1] not in ('Wrist','Thumb','Finger') or bone[-1] not in allowed:
                raise ValueError(f'{label}: contact with {bone}')
            v = Vector(self.points[i])
            point, normal, _, distance = prop.tree.find_nearest(v)
            if (v-point).dot(normal) < 0.:
                pressure = max(pressure, distance)
        if pressure > .35:
            raise ValueError(f'{label}: excess pressure {pressure*10:.2f} mm')
        return pressure

    def gap(self, prop, side):
        indices = np.flatnonzero((self.groups=='Finger'+side) | (self.groups=='Thumb'+side))
        return min(prop.tree.find_nearest(self.points[i])[3] for i in indices)


def verify(kind):
    b = KeeperMotion
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig = Keepers.build(kind)
    actions = b.build(kind,rig)
    skin, = (o for o in rig.children_recursive if o.type == 'MESH')
    labels = np.array([skin.vertex_groups[max(v.groups,key=lambda g:g.weight).group].name
                       for v in skin.data.vertices])
    faces = np.array([tuple(f.vertices) for f in skin.data.loop_triangles])
    arms = Part(labels,faces,'UpperArm','Forearm','Wrist','Thumb','Finger')
    tool = Part(labels,faces,'Tool')
    extra = Part(labels,faces,'Carry') if kind in (b.ADA,b.JO) else None
    scene, graph = bpy.context.scene, bpy.context.evaluated_depsgraph_get()
    coords = np.empty((len(labels),3), dtype=np.float32)
    checked = 0
    worst = gap = 0.
    for clip,last in b.LAST.items():
        action = actions[clip]
        rig.animation_data.action = action
        rig.animation_data.action_slot = action.slots[0]
        for i in range(last+1):
            scene.frame_set(i)
            skin.evaluated_get(graph).data.vertices.foreach_get('co',coords.reshape(-1))
            key = f'{Keepers.NAMES[kind]}/{clip}/{i}'
            arms.at(coords)
            tool.at(coords)
            allowed = {b.ADA:'L', b.BRAM:'LR'}.get(kind,'')
            worst = max(worst,arms.pressure(tool,allowed,key+' Tool'))
            if extra:
                extra.at(coords)
                if extra.tree.overlap(tool.tree):
                    raise ValueError(f'{key}: prop collision')
                worst = max(worst,arms.pressure(extra,'R' if kind==b.ADA else '',key+' Carry'))
            # The ledger hand releases to look up an entry or greet a visitor.
            if i%8 == 0 or i == last:
                gap = max(gap,arms.gap(tool,'L'))
                if kind != b.MIRA or clip not in ('Work','Greet','Talk'):
                    gap = max(gap,arms.gap(extra or tool,'R'))
            checked += 1
    print(f'{Keepers.NAMES[kind]} {checked} poses, estimated peak pressure {10*worst:.2f} mm, '
          f'largest sampled finger gap {10*gap:.2f} mm',flush=True)
    if gap>.35:
        raise ValueError(f'{Keepers.NAMES[kind]} lost contact with a prop')
    return checked


if __name__ == '__main__':
    total = sum(verify(kind) for kind in KeeperMotion.WORKERS)
    print(f'Foundry keeper contacts: {total} baked poses verified')
