"""Headless Blender verification for all in-place Pip actions.

    blender --background --factory-startup --disable-autoexec --python-exit-code 1
            --python Tools/Foundry/PipMotionCheck.py

The gait tests remove authored travel in centimetres or degrees. Runtime
turns, blends and collisions with uneven ground need separate playtests.
"""
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

sys.path.insert(0,str(Path(__file__).parent))
import Pip
import PipMotion as motion


def stance(clip, phase, point):
    if clip in motion.TURN:
        return motion.turn(motion.Z,motion.TURN[clip]*phase) @ point
    return point+motion.X*(motion.STRIDE[clip]*phase)


def verify(kind=0):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig = Pip.build_armature(kind)
    actions = motion.build(kind,rig)
    h = Pip.landmarks(kind)
    inv = {b.name:b.bone.matrix_local.inverted() for b in rig.pose.bones}
    count = 0
    ground = drift = seam = gap = skate = 0.
    peak = (0.,'',0,'')
    for clip,last in motion.LAST.items():
        action = actions[clip]
        if tuple(action.frame_range) != (0.,last):
            raise ValueError(f'Incorrect action range for {clip}')
        rig.animation_data.action = action
        rig.animation_data.action_slot = action.slots[0]
        start,planted,prev = {},{},{}
        heights = []
        for f in range(last+1):
            bpy.context.scene.frame_set(f)
            t = f/last
            expected = motion.pose(kind,clip,t,h)
            p = {}
            for b in rig.pose.bones:
                name = b.name
                p[name] = b.matrix @ inv[name]
                if not all(map(math.isfinite,b.head)):
                    raise ValueError(f'Invalid {name} in {clip} frame {f}')
                if f == 0:
                    start[name] = b.tail.copy()
                if f == last:
                    seam = max(seam,(start[name]-b.tail).length)
                drift = max(drift,(b.tail-expected[name] @ b.bone.tail_local).length)
                q = b.matrix.to_quaternion()
                if f:
                    angle = math.degrees(2.*math.acos(min(1.,abs(prev[name].dot(q)))))
                    peak = max(peak,(angle,clip,f,name))
                prev[name] = q
            heights.append((p['Body'] @ h['Body']).z)
            for i,name in enumerate(Pip.PAW):
                _,_,_,ankle,paw = Pip.limb(kind,i)
                foot = p[name]
                position = foot @ paw
                parent = Pip.PARENT[name]
                gap = max(gap,(foot @ ankle-p[parent] @ ankle).length)
                offset = position.z-motion.floor(kind,i,foot.to_quaternion())
                ground = max(ground,-offset)
                if clip in motion.MOVING:
                    phase = (t+motion.delay(clip,i))%1.
                    if phase <= motion.contact(clip):
                        # Check both centre and toes. A flat foot should
                        # not twist on the spot during a change in heading.
                        for j,local in enumerate((paw,paw+Vector((4.74,0.,0.)))):
                            world = stance(clip,phase,foot @ local)
                            prior = planted.setdefault((i,j),world)
                            skate = max(skate,(world-prior).length,abs(offset))
            count += 1
        if clip in motion.MOVING:
            height = max(heights)-min(heights)
            print(f'{clip}: spine excursion {height:.2f} cm')
            if height>5.:
                raise ValueError(f'Excess bounce in {clip}')
    print(f'{Pip.NAMES[kind]} {count} poses, peak errors mm ground {10*ground:.4f} '
          f'stance {10*skate:.4f} ankle {10*gap:.4f} bake {10*drift:.4f} '
          f'seam {10*seam:.4f}, max step {peak[0]:.2f} deg {peak[1]} {peak[2]} {peak[3]}')
    if max(ground,skate,gap,seam)>.01 or drift>.02 or peak[0]>19.:
        raise ValueError('Failed companion pose pass')
    return count


if __name__ == '__main__':
    print(f'Foundry companion: {verify()} Blender poses verified')
