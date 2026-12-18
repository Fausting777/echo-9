from pathlib import Path
import math, sys, json
import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
root = Path(args[0]).resolve() if args else Path.cwd()
art = root / 'art'
export = art / 'fbx'
export.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system = 'METRIC'
sc.unit_settings.scale_length = 1.0
def mat(n, rgb, rough, metallic=0, glow=0):
    m = bpy.data.materials.new(n)
    m.diffuse_color = (*rgb,1)
    m.use_nodes = True
    b = m.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value = (*rgb,1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metallic
    b.inputs['Emission Color'].default_value = (*rgb,1)
    b.inputs['Emission Strength'].default_value = glow
    return m
dark=mat('Graphite alloy',(.047,.058,.070),.52,.68)
metal=mat('Brushed armour',(.23,.26,.28),.41,.63)
grey=mat('Galvanized structural steel',(.37,.40,.41),.45,.71)
ink=mat('Rubber gasket',(.023,.026,.031),.81)
orange=mat('Amber enamel',(.81,.248,.055),.37,.30)
cream=mat('Ivory ceramic',(.80,.73,.60),.32,.08)
warm=mat('Amber practical lamp',(1,.41,.07),.28,.17,4.0)
teal=mat('Teal status emitter',(.045,.65,.58),.31,.18,2.4)
pipe=mat('Oxidized teal conduit',(.068,.27,.25),.57,.60)
red=mat('Optic amber',(.97,.22,.034),.30,.3,2.6)
def group(name):
    col=bpy.data.collections.new(name)
    sc.collection.children.link(col)
    return col
def setcol(ob,col):
    for old in list(ob.users_collection): old.objects.unlink(ob)
    col.objects.link(ob)
    return ob
def shape(ob,name,col,material,bevel):
    ob.name=name
    setcol(ob,col)
    ob.data.materials.append(material)
    if bevel:
        m=ob.modifiers.new('Machined bevel','BEVEL');m.width=bevel;m.segments=2
        n=ob.modifiers.new('Weighted normals','WEIGHTED_NORMAL');n.keep_sharp=True
    return ob
def cube(n,col,xyz,dims,m,bev=.016,r=(0,0,0)):
    bpy.ops.mesh.primitive_cube_add(size=1,location=xyz)
    ob=bpy.context.object;ob.dimensions=dims
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    ob.rotation_euler=r
    return shape(ob,n,col,m,bev)
def bar(n,col,a,b,w,d,m,bev=.015):
    a,b=Vector(a),Vector(b)
    ob=cube(n,col,(a+b)*.5,(w,d,(b-a).length),m,bev)
    ob.rotation_mode='QUATERNION'
    ob.rotation_quaternion=(b-a).to_track_quat('Z','Y')
    return ob
def rod(n,col,a,b,r,m,segments=16,bev=.008):
    a,b=Vector(a),Vector(b)
    bpy.ops.mesh.primitive_cylinder_add(vertices=segments,radius=r,depth=(b-a).length,location=(a+b)*.5)
    ob=bpy.context.object;ob.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler()
    return shape(ob,n,col,m,bev)
def prism(n,col,pairs,planes,m,bevel=.02):
    npts=len(pairs)
    verts=[(x,y,z) for y in planes for x,z in pairs]
    faces=[tuple(range(npts)),tuple(reversed(range(npts,2*npts)))]
    for i in range(npts):
        j=(i+1)%npts
        faces.append((j,i,i+npts,j+npts))
    mesh=bpy.data.meshes.new(n); mesh.from_pydata(verts,[],faces);mesh.validate();mesh.update()
    ob=bpy.data.objects.new(n,mesh);col.objects.link(ob);return shape(ob,n,col,m,bevel)
def bolts(n,col,x,y,z):
    return rod(n,col,(x,y-.025,z),(x,y+.025,z),.023,grey,8,.003)

corr=group('SM_CorridorBay')
cube('Structural floor',corr,(0,0,-.17),(3.36,4,.34),dark,.04)
cube('Ceiling',corr,(0,0,3.04),(3.34,4,.14),dark,.035)
for side in [-1,1]:
    cube('Side bulkhead',corr,(side*1.65,0,1.47),(.19,4,2.94),dark,.022)
    cube('Sill',corr,(side*1.49,0,.19),(.20,4,.18),metal,.024)
    rod('Side conduit',corr,(side*1.45,-1.84,.36),(side*1.45,1.84,.36),.065,pipe)
    for y in [-1.34,0,1.34]:
        cube('Inset wall panel',corr,(side*1.515,y,1.52),(.095,1.19,1.98),metal,.043)
        cube('Recessed plate',corr,(side*1.46,y,1.63),(.025,.84,1.27),grey,.024)
        cube('Industrial enamel stripe',corr,(side*1.441,y,1.48),(.015,.84,.12),orange,.004)
        cube('Armoured conduit clamp',corr,(side*1.44,y,.34),(.21,.105,.23),dark,.024)
        rod('Amber lamp',corr,(side*1.2,y-.43,2.79),(side*1.2,y+.43,2.79),.037,warm,12,.003)
        cube('Lamp housing',corr,(side*1.2,y,2.842),(.18,.98,.12),ink,.024)
for y in [-1.85,0,1.85]:
    poly=[(-1.46,.06),(-1.68,.37),(-1.68,2.54),(-1.24,2.99),(1.24,2.99),(1.68,2.54),(1.68,.37),(1.46,.06)]
    for a,b in zip(poly,poly[1:]):
        bar('Octagonal rib',corr,(a[0],y,a[1]),(b[0],y,b[1]),.16,.19,grey,.024)
    cube('Threshold',corr,(0,y,.045),(2.88,.18,.09),grey,.024)
for bay in [-1.39,-.48,.46,1.39]:
    for x in [-.67,.67]:
        cube('Grate undertray',corr,(x,bay,.012),(1.25,.78,.035),ink,.010)
        for i in range(10):
            cube('Grate slot bar',corr,(x,bay-.34+i*.074,.042),(1.22,.032,.035),metal,.005)
        for dx in [-.57,0,.57]:
            cube('Grate frame',corr,(x+dx,bay,.047),(.041,.78,.042),grey,.006)

drone=group('SM_SentinelDrone')
outline=[(-.57,.43),(-.39,.68),(-.26,.75),(-.13,1.08),(.13,1.08),(.26,.75),(.39,.68),(.57,.43),(.46,.29),(-.46,.29)]
prism('Triangular armoured chassis',drone,outline,[-.27,.27],dark,.041)
prism('Rear cooling shield',drone,[(x*.89,(z-.66)*.87+.66) for x,z in outline],[.26,.305],metal,.022)
prism('Face plate',drone,[(x*.85,(z-.66)*.82+.66) for x,z in outline],[-.335,-.244],metal,.029)
for index,(x,z) in enumerate([(0,.84),(-.235,.47),(.235,.47)]):
    rod('Optic sleeve',drone,(x,-.391,z),(x,-.309,z),.117,dark,16,.014)
    rod('Optic ring',drone,(x,-.414,z),(x,-.391,z),.087,grey,20,.003)
    rod('Recessed lens',drone,(x,-.424,z),(x,-.409,z),.053,red,20,.003)
    bolts('Service fastener',drone,x+.129,-.33,z+.053)
for s in [-1,1]:
    cube('Side armour shoulder',drone,(s*.358,0,.675),(.20,.43,.22),grey,.037,(0,s*-.34,0))
    for k in range(4):
        cube('Rear vents',drone,(s*.27,.304,.44+k*.038),(.18,.020,.013),ink,.004)
rod('Hover drive housing',drone,(0,0,.15),(0,0,.33),.232,dark,24,.02)
rod('Hover annulus',drone,(0,0,.127),(0,0,.151),.174,teal,24,.005)
rod('Thrust center',drone,(0,0,.118),(0,0,.150),.105,ink,20,.006)

cell=group('SM_EmergencyCell')
cube('Power cell casing',cell,(0,0,.27),(.51,.37,.45),dark,.035)
cube('Front armor plate',cell,(0,-.192,.27),(.43,.025,.42),orange,.023)
for z in [.07,.48]:
    cube('Cast end frame',cell,(0,0,z),(.64,.46,.12),orange,.044)
    cube('Frame recessed insert',cell,(0,-.241,z),(.40,.017,.067),ink,.013)
    rod('Handle',cell,(-.13,-.253,z),(.13,-.253,z),.027,grey,12,.006)
for x in [-.22,.22]:
    for y in [-.152,.152]:
        rod('Ceramic insulation sleeve',cell,(x,y,.126),(x,y,.416),.051,cream,16,.007)
        for z in [.126,.416]:
            rod('Sleeve cuff',cell,(x,y,z-.015),(x,y,z+.015),.058,metal,16,.004)
    for z in [.071,.477]:bolts('Corner fastener',cell,x,-.222,z)
cube('Recessed enamel guard',cell,(0,-.202,.27),(.23,.027,.29),ink,.024)
for i in range(4):
    cube('Hazard marking',cell,(0,-.220,.193+i*.047),(.179,.007,.012),orange,.002,(0,.24,0))
cube('Power ready indicator',cell,(0,.193,.275),(.09,.013,.043),teal,.010)

assets=[corr,drone,cell]
manifest={}
for col in assets:
    geom=list(col.objects)
    assert all(o.type=='MESH' and len(o.data.polygons)>0 for o in geom)
    dg=bpy.context.evaluated_depsgraph_get()
    bounds=[o.matrix_world @ Vector(v) for o in geom for v in o.bound_box]
    metrics=[]
    for o in geom:
        evaluated=o.evaluated_get(dg)
        me=evaluated.to_mesh()
        me.calc_loop_triangles()
        metrics.append(len(me.loop_triangles))
        evaluated.to_mesh_clear()
    assert sum(metrics)<35000
    bpy.ops.object.select_all(action='DESELECT')
    for o in geom:o.select_set(True)
    bpy.context.view_layer.objects.active=geom[0]
    bpy.ops.export_scene.fbx(filepath=str(export/(col.name+'.fbx')),use_selection=True,
        global_scale=1,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        object_types={'MESH'},use_mesh_modifiers=True,axis_forward='-Y',axis_up='Z',
        bake_anim=False,add_leaf_bones=False,mesh_smooth_type='FACE')
    manifest[col.name]={'parts':len(geom),'triangles_evaluated':sum(metrics),
        'dimensions_m':[round(max(p[i] for p in bounds)-min(p[i] for p in bounds),3) for i in range(3)]}
# Lay out an editable kit montage without altering export pivots.
for col, pos in [(corr,(0,0,0)),(drone,(2.75,-.30,.54)),(cell,(2.82,-1.44,.05))]:
    parent=bpy.data.objects.new(col.name+'_Display',None);col.objects.link(parent)
    for ob in list(col.objects):
        if ob!=parent:ob.parent=parent
    parent.location=pos
stage=group('Preview lights and camera')
cube('Studio floor',stage,(0,0,-.42),(200,200,.15),ink,0)
def point(ob,pos):
    ob.rotation_euler=(Vector(pos)-ob.location).to_track_quat('-Z','Y').to_euler()
def lamp(name,xyz,target,power,size,rgb):
    bpy.ops.object.light_add(type='AREA',location=xyz)
    obj=setcol(bpy.context.object,stage);obj.name=name;obj.data.energy=power;obj.data.size=size
    obj.data.color=rgb;point(obj,target)
lamp('Key', (1,-5,7),(0,0,1),1550,5,(.81,.87,1))
lamp('Amber rim',(-5,2,4),(0,0,1),1100,4,(1,.55,.3))
lamp('Teal edge',(4,1.0,2.9),(1,0,1),800,3,(.35,.95,.89))
bpy.ops.object.camera_add(location=(8.4,-12,6.8))
cam=setcol(bpy.context.object,stage);point(cam,(.50,0,1.10))
cam.data.type='ORTHO'; cam.data.ortho_scale=9.0; sc.camera=cam
sc.world=bpy.data.worlds.new('Dark studio world');sc.world.use_nodes=True
sc.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.105,.125,.18,1)
sc.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.31
sc.render.engine='CYCLES';sc.cycles.samples=12;sc.cycles.use_denoising=True
sc.render.resolution_x=1440;sc.render.resolution_y=960;sc.render.resolution_percentage=100
sc.render.image_settings.file_format='PNG';sc.render.filepath='//kit-preview.png'
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(art/'Echo9_AssetKit.blend'))
(art/'asset-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
print(json.dumps(manifest))
if '--render' in args:bpy.ops.render.render(write_still=True)

