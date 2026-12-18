import bpy, json
from pathlib import Path
from mathutils import Vector
root=Path.cwd()/'art'
meta=json.loads((root/'asset-manifest.json').read_text(encoding='utf-8'))
assert len(meta)==3
for n, m in meta.items():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(root/'fbx'/(n+'.fbx')))
    obs=[o for o in bpy.context.scene.objects if o.type=='MESH']
    assert len(obs)==m['parts'], (n,len(obs),m['parts'])
    tris=0
    bounds=[]
    for o in obs:
        o.data.calc_loop_triangles()
        tris+=len(o.data.loop_triangles)
        bounds.extend(o.matrix_world @ Vector(v) for v in o.bound_box)
    dims=[round(max(p[i] for p in bounds)-min(p[i] for p in bounds),3) for i in range(3)]
    assert tris==m['triangles_evaluated'], (n,tris,m['triangles_evaluated'])
    assert sorted(dims)==sorted(m['dimensions_m']) or all(abs(a-b)<.013 for a,b in zip(sorted(dims),sorted(m['dimensions_m']))), (n,dims)
    print(f'PASS {n}: {len(obs)} parts, {tris} tris, {dims} m')
bpy.ops.wm.open_mainfile(filepath=str(root/'Echo9_AssetKit.blend'))
assert all(bpy.data.collections.get(n) for n in meta)
print('PASS editable Blender file reopened')
