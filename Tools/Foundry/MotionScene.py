"""Bake component-space targets into editable Blender actions and preview them."""
import math

import bpy
from mathutils import Matrix, Vector, Quaternion


def _keep(track, first, last, tolerance, output):
    # Remove redundant keys by measuring the same linear blend used by the
    # player. Tight tolerances at the wrist keep the pads on the cassette.
    if last <= first+1:
        return
    a, b = track[first], track[last]
    split, peak = 0, tolerance*tolerance
    for i in range(first+1, last):
        t = (i-first)/(last-first)
        error = sum((lo+t*(hi-lo)-target)**2 for lo, hi, target in zip(a, b, track[i]))
        if error > peak:
            peak, split = error, i
    if split:
        output.add(split)
        _keep(track, first, split, tolerance, output)
        _keep(track, split, last, tolerance, output)


def _keys(action, path, group, track, tolerance):
    last = len(track)-1
    kept = {0, last}
    _keep(track, 0, last, tolerance, kept)
    frames = sorted(kept)
    for axis in range(len(track[0])):
        curve = action.fcurves.new(path, index=axis, action_group=group)
        curve.keyframe_points.add(len(frames))
        points = [v for f in frames for v in (f, track[f][axis])]
        curve.keyframe_points.foreach_set('co', points)
        for key in curve.keyframe_points:
            key.interpolation = 'LINEAR'
        curve.update()


def _channels(action, path, group, matrices, moving=True):
    rotations, locations = [], []
    for m in matrices:
        q = m.to_quaternion().normalized()
        if rotations and q.dot(rotations[-1]) < 0:
            q.negate()
        rotations.append(q)
        if moving:
            locations.append(m.translation)
        elif m.translation.length > .0006:
            raise ValueError(f'Parent joint slipped on {group}: {m.translation}')
    if not moving:
        locations = [Vector((0., 0., 0.))]*len(rotations)
    _keys(action, path+'rotation_quaternion', group, rotations, .000035)
    _keys(action, path+'location', group, locations, .00055)


def bake(rig, poses, clip, duration, markers, *, title='Mercy', translating=None):
    """Convert absolute rotation fields to parent-relative Blender keys."""
    act = bpy.data.actions.new(title+' / '+clip)
    act['seconds'] = duration
    act.use_fake_user = True
    for i, name in markers.items():
        act.pose_markers.new(name).frame = i
    for b in rig.pose.bones:
        name = b.name
        b.rotation_mode = 'QUATERNION'
        rest = b.bone.matrix_local.copy()
        rest_inv = rest.inverted()
        relative = [(p[b.parent.name].inverted() @ p[name] if b.parent else p[name])
                    for p in poses]
        mats = [rest_inv @ d @ rest for d in relative]
        moving = name.startswith('forearm_') if translating is None else name in translating
        _channels(act, b.path_from_id()+'.', name, mats, moving)
    if not rig.animation_data:
        rig.animation_data_create()
    return act


def _control(collection, name, parent):
    ob = bpy.data.objects.new(name, None)
    collection.objects.link(ob)
    ob.empty_display_size = .8
    ob.empty_display_type = 'PLAIN_AXES'
    ob.rotation_mode = 'QUATERNION'
    ob.parent = parent
    return ob


def _trigger(trigger):
    pivot = Vector((32.3, 16., -17.75))
    q = Quaternion((0., 1., 0.), math.radians(5.*trigger))
    m = q.to_matrix().to_4x4()
    m.translation = pivot-q @ pivot
    return m


def setup(rig, parts, action, label, rows, seconds, markers, frame, squeeze):
    """Illustrate arm and weapon timing in the same perspective as gameplay.

    This is an editor-only operation. Everything except the single outer
    mirror keeps the positive-Y trigger side used by the renderer.
    """
    scene = bpy.context.scene
    collection = bpy.data.collections.new('Mercy / '+label+' study')
    scene.collection.children.link(collection)
    mirror = _control(collection, 'Player space • +Y right', None)
    mirror.scale.y = -1.
    grip = _control(collection, 'Shoulder / '+label, mirror)
    rig.parent = grip
    rig.animation_data_create().action = action
    for name, objects in [('Grip', ()), *parts.items()]:
        if name == 'Body':
            control = grip
        else:
            control = grip if name == 'Grip' else _control(collection, name+' / '+label, grip)
            mats = [frame(r, name) if name != 'Trigger' else _trigger(squeeze(label, i/(len(rows)-1)))
                    for i, r in enumerate(rows)]
            act = bpy.data.actions.new('Prop / '+label+' / '+name)
            _channels(act, '', name, mats)
            control.animation_data_create().action = act
        for ob in objects:
            ob.parent = control
    camera = bpy.data.cameras.new('First person • Mercy')
    camera.sensor_fit = 'HORIZONTAL'
    camera.angle = math.radians(88)
    camera.clip_start = .2
    camera.clip_end = 500.
    cam = bpy.data.objects.new(camera.name, camera)
    collection.objects.link(cam)
    cam.rotation_euler = Vector((1., 0., 0.)).to_track_quat('-Z', 'Y').to_euler()
    scene.camera = cam
    scene.render.resolution_x, scene.render.resolution_y = 1920, 1080
    scene.render.resolution_percentage = 100
    scene.render.fps = max(1, round((len(rows)-1)/seconds))
    scene.render.fps_base = scene.render.fps*seconds/(len(rows)-1)
    scene.frame_start, scene.frame_end = 0, len(rows)-1
    for i, key in markers.items():
        scene.timeline_markers.new(key, frame=i)
    scene.frame_set(0)
    return scene
