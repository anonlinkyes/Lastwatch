"""Build editable Lastwatch Blender scenes and the game skeleton exchange.

Usage in background Blender: --python Tools/Foundry/Cast.py -- keepers
or -- foes or -- companion. Pass a zero-based index for one study.
"""
from pathlib import Path
import sys
import bpy

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Export


def character(model, movement, kind):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = .01
    scene.render.fps = 60
    name = model.NAMES[kind]
    rig = model.build(kind)
    rig.data.pose_position = 'REST'
    bpy.context.view_layer.update()
    bones = list(rig.data.bones)
    assert len(bones) >= 22 and sum(not b.parent for b in bones)==1
    meshes = [o for o in rig.children_recursive if o.type=='MESH']
    assert meshes, name
    Export.write_model(name, meshes, bones, 0 if '--quick' in sys.argv else 24)
    rig.data.pose_position = 'POSE'
    actions = movement.build(kind,rig)
    Export.write_poses(rig, bones, actions, movement.LAST, name)
    clip = 'Work' if name in ('Mira','Ada','Jo','Bram') else 'Walk'
    rig.animation_data.action = actions[clip]
    if len(actions[clip].slots)==1:
        rig.animation_data.action_slot=actions[clip].slots[0]
    scene.frame_start = 0
    scene.frame_end = movement.LAST[clip]
    scene.render.fps = max(1,round(scene.frame_end / movement.duration(kind,clip)))
    scene.frame_set(0)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(Export.OUT/(name+'.blend')), compress=True)


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--')+1:]
    if args[0] == 'keepers':
        import Keepers as model
        import KeeperMotion as performance
    elif args[0] == 'foes':
        import Foes as model
        import FoeMotion as performance
    else:
        if args[0] != 'companion':
            raise ValueError('Select keepers, foes or companion')
        import Pip as model
        import PipMotion as performance
    Export.OUT = Export.OUT/'Cast'
    Export.OUT.mkdir(exist_ok=True)
    for index in ([int(a) for a in args[1:] if a.isdigit()] or range(len(model.NAMES))):
        character(model, performance, index)
