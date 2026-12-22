"""Validate the actual skinned cast in a fresh, headless Blender scene.

    blender --background --factory-startup --disable-autoexec --python-exit-code 1
            --python Tools/Foundry/CastCheck.py

Append e.g. "-- --group foes --quick" or "-- --name Mira --report audit.json".
Default playback visits every authored frame in all three families. Quick mode
samples 13 poses per clip. Both modes sample area changes at 13 poses per clip.
Uses only Blender's bundled Python and NumPy. No assets are exported.

Run KeeperMotionCheck, FoeMotionCheck and PipMotionCheck for timing and IK,
and KeeperMotionContact for civilian tool contacts. This check measures the
render mesh including props, clothing, hair and accessories on a flat floor.
It does not simulate runtime blending, equipment, terrain, or spectator LODs.
"""
import argparse
import json
from pathlib import Path
import re
import sys

import bmesh
import bpy
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
import Foes
import FoeMotion
import Keepers
import KeeperMotion
import Pip
import PipMotion


FAMILIES = {'keepers':(Keepers,KeeperMotion), 'foes':(Foes,FoeMotion), 'pip':(Pip,PipMotion)}
FLOOR_TOLERANCE_CM = .01
MIN_TRIANGLE_CM2 = 1.e-7


def require(test,message):
    if not test:
        raise ValueError(message)


def shells(mesh):
    """Count closed surface pieces. Stitching, fur locks and buckles are intentional shells."""
    bm=bmesh.new()
    try:
        bm.from_mesh(mesh)
        for edge in bm.edges:
            require(edge.is_manifold and edge.is_contiguous,
                    f'{mesh.name} edge {edge.index} has an opening or inconsistent winding')
        count=0
        for seed in bm.verts:
            if seed.tag:
                continue
            require(seed.link_faces,f'{mesh.name} vertex {seed.index} is loose')
            seed.tag=True
            todo=[seed]
            while todo:
                v=todo.pop()
                for edge in v.link_edges:
                    other=edge.other_vert(v)
                    if not other.tag:
                        other.tag=True
                        todo.append(other)
            count+=1
        return count
    finally:
        bm.free()


def areas(xyz,tri):
    p,q,r=xyz[tri[:,0]],xyz[tri[:,1]],xyz[tri[:,2]]
    return np.linalg.norm(np.cross(q-p,r-p),axis=1)*.5


def validate(rig,model,kind):
    name=model.NAMES[kind]
    require(rig.type=='ARMATURE' and len(rig.children)==1,f'{name} needs one armature and one skin')
    obj=rig.children[0]
    require(obj.type=='MESH',f'{name} armature child is not a mesh')
    for item in (rig,obj):
        require(np.allclose(np.asarray(item.matrix_world),np.eye(4),atol=1.e-5,rtol=0.),
                f'{item.name} has unapplied object transforms')
    require(len(obj.modifiers)==1 and obj.modifiers[0].type=='ARMATURE' and
            obj.modifiers[0].object==rig,f'{name} skin needs its original armature modifier')
    parents={bone.name:bone.parent.name if bone.parent else None for bone in rig.data.bones}
    require(parents==model.PARENT,f'{name} joint hierarchy changed')
    for joint,anchor in model.landmarks(kind).items():
        require((rig.data.bones[joint].head_local-anchor).length<.001,
                f'{name} {joint} bind point differs from the motion rig')
    mesh=obj.data
    require(mesh.materials and all(slot and re.fullmatch('[A-Fa-f0-9]{6}',slot.name)
                                   for slot in mesh.materials),f'{name} malformed colour slots')
    require(mesh.uv_layers and len(mesh.uv_layers[0].data)==len(mesh.loops),f'{name} missing UV0')
    uv=np.empty(2*len(mesh.loops),dtype=np.float32)
    mesh.uv_layers[0].data.foreach_get('uv',uv)
    require(np.isfinite(uv).all(),f'{name} non-finite UVs')
    count=shells(mesh)
    names=[g.name for g in obj.vertex_groups]
    require(set(names)<=set(parents),f'{name} references missing joints')
    dominant=[]
    used=set()
    for v in mesh.vertices:
        weights=[g.weight for g in v.groups]
        require(1<=len(weights)<=4 and min(weights)>=0. and abs(sum(weights)-1.)<1.e-5,
                f'{name} vertex {v.index} has invalid weights {weights}')
        label=names[max(v.groups,key=lambda g:g.weight).group]
        if model is Pip and any(names[g.group] in ('Bell','Satchel') for g in v.groups):
            require(len(weights)==1,f'Pip vertex {v.index} shares an optional accessory influence')
        dominant.append(label)
        used.add(label)
    if model is Pip:
        require({'Bell','Satchel'}<=used,'Pip requires independently hideable bell and pouch')
    vertices=np.empty((len(mesh.vertices),3),dtype=np.float32)
    mesh.vertices.foreach_get('co',vertices.reshape(-1))
    require(np.isfinite(vertices).all(),f'{name} non-finite rest vertices')
    mesh.calc_loop_triangles()
    tri=np.empty((len(mesh.loop_triangles),3),dtype=np.int32)
    mesh.loop_triangles.foreach_get('vertices',tri.reshape(-1))
    base=areas(vertices,tri)
    require(len(base)>0 and np.min(base)>MIN_TRIANGLE_CM2,f'{name} has a degenerate rest triangle')
    info=dict(name=name,bones=len(parents),vertices=len(vertices),triangles=len(tri),
              pieces=count,materials=len(mesh.materials),clips={},poses=0,area_samples=0)
    return obj,vertices,tri,base,dominant,info


def verify(model,motion,kind,quick=False):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig=model.build(kind)
    bpy.context.view_layer.update()
    obj,xyz,tri,base,dominant,info=validate(rig,model,kind)
    actions=motion.build(kind,rig)
    graph=bpy.context.evaluated_depsgraph_get()
    scene=bpy.context.scene
    name=info['name']
    worst=(float('inf'),'',0,0)
    peak=(0.,'',0,0)
    for clip,last in motion.LAST.items():
        act=actions[clip]
        rig.animation_data.action=act
        rig.animation_data.action_slot=act.slots[0]
        require(tuple(act.frame_range)==(0.,last),f'{name} invalid {clip} frame range')
        samples={round(last*j/12) for j in range(13)}
        poses=sorted(samples) if quick else range(last+1)
        lowest=(float('inf'),0,0)
        for frame in poses:
            scene.frame_set(frame)
            evaluated=obj.evaluated_get(graph).data
            require(len(evaluated.vertices)==len(xyz),f'{name} {clip} changed topology')
            evaluated.vertices.foreach_get('co',xyz.reshape(-1))
            require(np.isfinite(xyz).all(),f'{name} {clip} {frame} has non-finite coordinates')
            low=int(np.argmin(xyz[:,2]))
            lowest=min(lowest,(float(xyz[low,2]),frame,low))
            info['poses']+=1
            if frame in samples:
                current=areas(xyz,tri)
                require(np.isfinite(current).all() and np.min(current)>0.,
                        f'{name} {clip} {frame} has a collapsed triangle')
                # Tiny eyelid and lip seals open in dialogue. Report the
                # highest visible stretch for art review, without mistaking
                # an intentional expression for a failed structural check.
                ratio=np.where(np.abs(current-base)>.035,current/base,0.)
                index=int(np.argmax(ratio))
                peak=max(peak,(float(ratio[index]),clip,frame,index))
                info['area_samples']+=1
        height,frame,vertex=lowest
        worst=min(worst,(height,clip,frame,vertex))
        info['clips'][clip]=dict(poses=len(poses),min_z_cm=height,at_frame=frame,
                                 joint=dominant[vertex],vertex=vertex)
    height,clip,frame,vertex=worst
    info['min_z_cm']=height
    info['largest_area_ratio']=dict(ratio=peak[0],clip=peak[1],frame=peak[2],triangle=peak[3],
                                    joint=dominant[tri[peak[3],0]])
    print(f"{name} {info['vertices']} verts, {info['triangles']} tris, {info['bones']} bones, "
          f"{info['materials']} slots, {info['pieces']} closed pieces, {info['poses']} poses. "
          f"Min height {height:.5f} cm on {dominant[vertex]} at {clip} {frame}. "
          f"Max area ratio {peak[0]:.3f}x at {peak[1]} {peak[2]}.",flush=True)
    require(height>=-FLOOR_TOLERANCE_CM,
            f'{name} {clip} {frame} {dominant[vertex]} vertex {vertex} reaches {height:.5f} cm')
    return info


def main(args):
    parser=argparse.ArgumentParser(description='Blender mesh and skin regression checks')
    parser.add_argument('--group',choices=tuple(FAMILIES)+('all',),default='all')
    parser.add_argument('--name',action='append',help='Only check this character, repeatable')
    parser.add_argument('--quick',action='store_true',help='Sample 13 frames per action')
    parser.add_argument('--report',type=Path,help='Optional output path for per-clip JSON')
    opts=parser.parse_args(args)
    require(bpy.app.background,'Run CastCheck from a fresh Blender background process')
    targets={label.casefold() for label in opts.name or []}
    todo=[(model,motion,k) for family,(model,motion) in FAMILIES.items()
          if opts.group in ('all',family) for k,name in enumerate(model.NAMES)
          if not targets or name.casefold() in targets]
    unknown=targets-{m.NAMES[k].casefold() for m,_,k in todo}
    require(not unknown,f'Unknown names for {opts.group} {sorted(unknown)}')
    results=[verify(model,motion,kind,opts.quick) for model,motion,kind in todo]
    summary=dict(quick=opts.quick,blender=bpy.app.version_string,models=results,
                 poses=sum(r['poses'] for r in results),area_samples=sum(r['area_samples'] for r in results))
    if opts.report:
        opts.report.parent.mkdir(parents=True,exist_ok=True)
        opts.report.write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8')
    print(f"CastCheck passed {len(results)} models, {summary['poses']} mesh poses and "
          f"{summary['area_samples']} area samples",flush=True)


if __name__=='__main__':
    main(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
