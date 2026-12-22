"""Headless Blender regression checks for the visitors.

    blender --background --factory-startup --disable-autoexec --python-exit-code 1
            --python Tools/Foundry/FoeMotionCheck.py

The local motion checks use the contact model. Collision meshes, varying
ground elevation and the live target reach pass still require game tests.
"""
from pathlib import Path
import math
import sys

import bpy

sys.path.insert(0,str(Path(__file__).parent))
import Foes
import FoeMotion as motion


def verify(kind):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig = Foes.build_armature(kind)
    actions = motion.build(kind,rig)
    h = Foes.landmarks(kind)
    inv = {b.name:b.bone.matrix_local.inverted() for b in rig.pose.bones}
    rest = motion.pose(kind,'Idle',0.,h)
    tested, ground, slip, drift, discontinuity = 0,0.,0.,0.,0.
    maximum_step, acceleration = 0.,0.
    strikes = []
    for clip, span in motion.LAST.items():
        action = actions[clip]
        rig.animation_data.action = action
        rig.animation_data.action_slot = action.slots[0]
        if tuple(action.frame_range) != (0.,span):
            raise ValueError(f'Wrong action span for {clip}')
        start, previous, planted, centre = {},{},{},[]
        for i in range(span+1):
            bpy.context.scene.frame_set(i)
            t = i/span
            expected = motion.pose(kind,clip,t,h)
            p = {}
            for bone in rig.pose.bones:
                name = bone.name
                p[name] = bone.matrix @ inv[name]
                if not all(map(math.isfinite,bone.head)):
                    raise ValueError(f'Invalid {name} in {clip} at {i}')
                if i == 0:
                    start[name] = bone.tail.copy()
                if i == span and (clip in motion.STRIDE or clip=='Idle'):
                    discontinuity = max(discontinuity,(bone.tail-start[name]).length)
                if ((i == 0 and clip in ('Swing','SwingR','Stagger','Fall')) or
                        (i == span and clip in ('Swing','SwingR','Stagger','Rise'))):
                    discontinuity = max(discontinuity,(bone.tail-rest[name] @ bone.bone.tail_local).length)
                target = expected[name] @ bone.bone.tail_local
                drift = max(drift,(target-bone.tail).length)
                rotation = bone.matrix.to_quaternion()
                if i:
                    delta = abs(rotation.dot(previous[name]))
                    maximum_step = max(maximum_step,math.degrees(2.*math.acos(min(1.,delta))))
                previous[name] = rotation
            centre.append((p['Pelvis'] @ h['Pelvis']).z)
            for side,s in motion.SIDES:
                f = p['Foot'+side]
                boot = f @ h['Foot'+side]
                height = boot.z-motion.floor(kind,side,f.to_quaternion())
                ground = max(ground,-height)
                if clip in motion.STRIDE:
                    phase = (t+(.5 if s>0 else 0.))%1.
                    if phase < motion.contact(kind,side,clip):
                        step = boot.x+phase*motion.CYCLE[kind]*motion.STRIDE[clip]
                        slip = max(slip,abs(step-planted.setdefault(side,step)),abs(height))
                if clip == 'Fall':
                    for digit in (-1,0,1):
                        claw = h['Wrist'+side]+Foes.finger(kind,digit)[-1]
                        ground = max(ground,-(p['Claw'+side] @ claw).z)
            if clip.startswith('Swing') and i==48:
                lead = 'WristR' if clip=='SwingR' else 'WristL'
                gain = (p[lead] @ h[lead]-rest[lead] @ h[lead]).x
                strikes.append(gain)
            tested += 1
        if clip in motion.STRIDE:
            heights = centre[-2:-1]+centre
            acceleration = max(acceleration,max(abs(a+c-2.*b)
                               for a,b,c in zip(heights,heights[1:],heights[2:])))
    print(f'{Foes.NAMES[kind]} {tested} poses, max errors mm ground {10*ground:.4f} '
          f'stance {10*slip:.4f} bake {10*drift:.4f} seam {10*discontinuity:.4f}, '
          f'peak step {maximum_step:.2f} deg, pelvis delta {acceleration:.3f} cm/frame², '
          f'strike gains cm {[round(g,1) for g in strikes]}',flush=True)
    if (ground>.005 or slip>.005 or drift>.02 or discontinuity>.005 or
            maximum_step>18. or acceleration>.14 or len(strikes)!=2 or min(strikes)<18.):
        raise ValueError(f'{Foes.NAMES[kind]} failed the foe pose pass')
    return tested


if __name__ == '__main__':
    count = sum(verify(k) for k in range(len(Foes.NAMES)))
    print(f'Foundry foes: {count} Blender poses verified')
