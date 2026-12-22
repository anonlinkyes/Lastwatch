"""Blender headless validation for Mercy's fitted gloves and five prop groups.

Run from the game root after Lastwatch.Foundry.Reference with Blender 4.5:
    blender --background --factory-startup --disable-autoexec --python-exit-code 1
            --python Tools/Foundry/MotionCheck.py

No files are written. These tests check the authored geometry and timing.
Compressed Unreal playback, attachments, live targets and transitions still
require the separate packaged first-person capture pass.
"""
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Matrix
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).parent))
import Arms
import Motion
import MotionScene
import Rifle


def geometry(objects):
    coords, faces, labels = [], [], []
    for obj in objects:
        start = len(coords)
        coords.extend(obj.matrix_world @ v.co for v in obj.data.vertices)
        for f in obj.data.loop_triangles:
            faces.append(tuple(start+j for j in f.vertices))
            labels.append(obj.name)
    return coords, faces, labels


def _verify_order(rig, actions):
    if len(actions) != len(Motion.LAST) or len(rig.pose.bones) < 35:
        raise ValueError('Expected both hands and every authored action')
    for clip, last in Motion.LAST.items():
        if tuple(actions[clip].frame_range) != (0., float(last)):
            raise ValueError('Incorrect action range for '+clip)


def run():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    samples = json.loads(Path('Saved/Foundry/References.json').read_text())
    rig = Arms.build()
    parts = Rifle.build()
    actions = Motion.build(rig, parts, samples)
    _verify_order(rig, actions)
    scene = bpy.context.scene
    graph = bpy.context.evaluated_depsgraph_get()
    skin, = (o for o in rig.children_recursive if o.type == 'MESH')
    # Thumb and two leading finger pads oppose each other across the end
    # of the tray. The side of the ring finger supports its lower edge.
    pads = {'thumb_03_l': [], 'index_03_l': [], 'middle_03_l': [], 'ring_02_l': []}
    for v in skin.data.vertices:
        group = max(v.groups, key=lambda w: w.weight).group
        finger = skin.vertex_groups[group].name
        if finger in pads:
            pads[finger].append(v.index)
    if any(not indices for indices in pads.values()):
        raise ValueError('Missing opposition or bearing surface')
    shapes = {key: geometry(obs) for key, obs in parts.items()}
    still = {key: BVHTree.FromPolygons(coords, faces, all_triangles=True)
             for key, (coords, faces, _) in shapes.items()}
    maximum_bend, maximum_held, maximum_gap, maximum_error = 0., 0., 0., 0.
    play = Motion.Performance(samples)
    checked, failures, interferences = 0, 0, []
    for clip, action in actions.items():
        rig.animation_data.action = action
        rig.animation_data.action_slot = action.slots[0]
        ref = Motion.rows(samples, clip)
        end = len(ref)-1
        first = {}
        for f, row in enumerate(ref):
            scene.frame_set(f)
            expected = play.pose(clip, f/end, ref[0] if clip == 'Sprint' and f == end else row)
            for bone in rig.pose.bones:
                tail = bone.tail
                if not all(map(math.isfinite, tail)):
                    raise ValueError(f'Invalid {bone.name} in {clip}/{f}')
                if f == 0:
                    first[bone.name] = tail.copy()
                if clip == 'Sprint' and f == end and (tail-first[bone.name]).length > .001:
                    raise ValueError('Visible jump on the sprint seam')
                target = expected[bone.name] @ bone.bone.tail_local
                maximum_error = max(maximum_error, (tail-target).length)
                if bone.name.startswith('hand_'):
                    side = bone.name[-1]
                    # Measure the actual anatomy. Rotating the rest arm
                    # with the wrist would ignore a bent bind position.
                    knuckles = [rig.pose.bones[d+'_01_'+side].head for d in Arms.ORDER]
                    centre = sum(knuckles[1:],knuckles[0].copy())/len(knuckles)
                    bend = math.degrees((bone.head-bone.parent.head).angle(centre-bone.head))
                    maximum_bend = max(maximum_bend, bend)
                    if side == 'l' and clip == 'Reload' and 51 <= f <= 154:
                        maximum_held = max(maximum_held, bend)
            glove = BVHTree.FromObject(skin, graph, deform=True)
            for group, (coords, faces, labels) in shapes.items():
                move = MotionScene._trigger(Motion.squeeze(clip, f/end)) if group=='Trigger' else Motion.frame(row, group)
                test = still[group] if move == Matrix.Identity(4) else BVHTree.FromPolygons(
                    [move @ p for p in coords], faces, all_triangles=True)
                collision = glove.overlap(test)
                if collision:
                    failures += 1
                    if len(interferences)<10:
                        interferences.append((clip, f, labels[collision[0][1]]))
                if group == 'Pack' and clip == 'Reload' and 51 <= f <= 154:
                    verts = skin.evaluated_get(graph).data.vertices
                    for indices in pads.values():
                        gap = min(test.find_nearest(verts[j].co)[3] for j in indices)
                        maximum_gap = max(maximum_gap, gap)
            checked += 1
    print(f'Foundry motion: {checked} samples, {failures} overlaps, '
          f'peak wrist bend {maximum_bend:.3f} deg, grip {maximum_held:.3f} deg, '
          f'peak pad gap {maximum_gap*10:.3f} mm, '
          f'peak joint drift {maximum_error*10:.4f} mm')
    if maximum_bend > 45. or maximum_held > 25. or maximum_gap > .045 or maximum_error > .005 or failures:
        raise ValueError(f'Check Mercy contact and timing. First interferences {interferences}')


if __name__ == '__main__':
    run()
