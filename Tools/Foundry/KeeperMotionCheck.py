"""Run from the Lastwatch root in headless Blender, without exporting.

    blender --background --factory-startup --disable-autoexec --python-exit-code 1
            --python Tools/Foundry/KeeperMotionCheck.py

Checks authored contacts, stance, loops and playback of the generated Blender
curves. Separate game captures must verify the runtime blending and wardrobe.
"""
import math
from pathlib import Path
import sys

import bpy

sys.path.insert(0,str(Path(__file__).parent))
import Keepers
import KeeperMotion as motion


def verify(kind):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig = Keepers.build_armature(kind)
    actions = motion.build(kind,rig)
    h = Keepers.landmarks(kind)
    inv = {b.name:b.bone.matrix_local.inverted() for b in rig.pose.bones}
    tested, misses, angle, floor, slip, drift = 0,0.,0.,0.,0.,0.
    swing = (0.,'',0,'')
    for clip, span in motion.LAST.items():
        action = actions[clip]
        misses = max(misses,action['reach_error_cm'])
        rig.animation_data.action = action
        rig.animation_data.action_slot = action.slots[0]
        if tuple(action.frame_range) != (0.,span):
            raise ValueError(f'Wrong action span for {clip}')
        start, previous, planted = {},{},{}
        for i in range(span+1):
            bpy.context.scene.frame_set(i)
            t = i/span
            expected,_ = motion.pose(kind,clip,t,h)
            p = {}
            for bone in rig.pose.bones:
                name = bone.name
                p[name] = bone.matrix @ inv[name]
                if not all(map(math.isfinite,bone.head)):
                    raise ValueError(f'Invalid {name} in {clip} at {i}')
                if i == 0:
                    start[name] = bone.tail.copy()
                if i == span and (clip in motion.STRIDE or clip in ('Idle','Work','Talk','Rifle')):
                    if (bone.tail-start[name]).length > .005:
                        raise ValueError(f'{name} discontinuity on {clip} seam')
                target = expected[name] @ bone.bone.tail_local
                drift = max(drift,(target-bone.tail).length)
                rotation = bone.matrix.to_quaternion()
                if i:
                    delta = abs(rotation.dot(previous[name]))
                    degrees = math.degrees(2.*math.acos(min(1.,delta)))
                    swing = max(swing,(degrees,clip,i,name))
                previous[name] = rotation
            for side,s in motion.SIDES:
                f = p['Foot'+side]
                boot = f @ h['Foot'+side]
                height = boot.z-motion.support_height(kind,side,f.to_quaternion())
                floor = max(floor,-height)
                if clip in motion.STRIDE:
                    phase = (t+(.5 if s>0 else 0.))%1.
                    if phase < motion.stride_contact(clip):
                        step = boot.x+phase*motion.STRIDE[clip]
                        slip = max(slip,abs(step-planted.setdefault(side,step)),abs(height))
                wrist = p['Wrist'+side] @ h['Wrist'+side]
                elbow = p['Forearm'+side] @ h['Forearm'+side]
                extended = p['Wrist'+side].to_quaternion() @ motion.X
                angle = max(angle,math.degrees((wrist-elbow).angle(extended)))
            tested += 1
    print(f'{Keepers.NAMES[kind]} {tested} poses, max errors mm '
          f'prop {10*misses:.4f} floor {10*floor:.4f} stance {10*slip:.4f} '
          f'bake {10*drift:.4f}, peak wrist angle {angle:.2f}, '
          f'peak step {swing[0]:.2f} deg {swing[1]} {swing[2]} {swing[3]}',flush=True)
    if misses>.005 or floor>.005 or slip>.005 or drift>.02 or angle>43.:
        raise ValueError(f'{Keepers.NAMES[kind]} failed the keeper pose pass')
    return tested


if __name__ == '__main__':
    count = sum(verify(k) for k in range(len(Keepers.NAMES)))
    print(f'Foundry keepers: {count} Blender poses verified')
