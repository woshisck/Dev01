"""Run via UnrealEditor-Cmd -run=pythonscript -script=<this file> on RTS_Dungeon."""
import math
from collections import defaultdict
import unreal as u

actors = u.get_editor_subsystem(u.EditorActorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert level.load_level('/Game/RTS/RTS_Dungeon')
tag = 'CastleArcade'
existing = actors.get_all_level_actors()


def floors():
    return sorted(tuple((v.x, v.y, v.z) for v in a.get_actor_bounds(False))
                  for a in actors.get_all_level_actors()
                  if a.actor_has_tag('DungeonCastleFloor'))


before = floors()
assert len(before) == 109
old = [a for a in existing if a.actor_has_tag(tag)]
if old:
    assert actors.destroy_actors(old)

# Coordinates in cm. Keep all decoration out of collision and the simulation floor query.
batches = defaultdict(list)


def piece(x, y, z, w, d, h, material, shape='Cube', roll=0, yaw=0):
    transform = u.Transform()
    transform.translation = u.Vector(x, y, z)
    transform.rotation = u.Rotator(0, roll, yaw).quaternion()
    transform.scale3d = u.Vector(w / 100, d / 100, h / 100)
    batches[shape, material].append(transform)


def spawn(cls, label, pos):
    a = actors.spawn_actor_from_class(cls, pos, u.Rotator())
    a.set_actor_label(label)
    a.set_folder_path('Castle/Arcades')
    a.set_editor_property('tags', [tag])
    return a


def glow(x, y, z, warm):
    light = spawn(u.PointLight, 'Votive' if warm else 'Moonlight', u.Vector(x,y,z)).light_component
    light.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_editor_property('cast_shadows', False)
    light.set_editor_property('intensity', 95 if warm else 240)
    light.set_editor_property('attenuation_radius', 420 if warm else 800)
    light.set_light_color(u.LinearColor(1,.35,.07,1) if warm else u.LinearColor(.19,.48,1,1))


# Leave the existing carpet, compass inlays and stair nosings above the paving.
rooms = [(60,4,69,11,0), (57,16,72,26,320), (58,31,71,42,720),
         (61,42,68,44,720), (74,30,83,41,720), (45,19,53,31,320),
         (75,14,84,23,320), (47,5,56,14,0)]
for left, front, right, back, z in rooms:
    for i in range(left*2, right*2):
        for j in range(front*2, back*2):
            stone = ('Slate','Slate','Shale','Slate','Paving','Slate','Shale')[(i*17+j*11+i*j)%7]
            piece(i*100+50,j*100+50,z-2,98,98,5,stone)
    for x in (left*200+66,right*200-66):
        length = (back-front)*200
        for width, color, top in [(64,'Ink',1),(52,'Brass',1.4),(46,'Shale',1.8)]:
            piece(x,(front+back)*100,z+top-2,width,length,4,color)
        for j in range(front,back):
            piece(x,j*200+100,z+2,23,23,1,'Brass',yaw=45)

# North-facing perimeter runs only. Leave every doorway at its full original width.
runs = [(60,63,11,0),(66,69,11,0),(57,63,26,320),(66,72,26,320),
        (58,61,42,720),(68,71,42,720),(61,68,44,720),(74,83,41,720),
        (45,48,31,320),(51,53,31,320),(75,84,23,320),(51,56,14,0)]
for left,right,back,z in runs:
    y = back*200
    count = max(1,round((right-left)/3))
    span = (right-left)*200/count
    for k in range(count+1):
        x = left*200+k*span
        for bottom,h,w,m in [(0,85,125,'Ink'),(85,28,110,'Brass'),(113,370,89,'Slate'),
                             (483,24,102,'Brass'),(507,68,128,'Shale')]:
            piece(x,y+26,z+bottom+h/2,w,w,h,m,'Cylinder')
    for k in range(count):
        x = left*200+(k+.5)*span
        velvet = back in (42,44,41)
        for row in range(8):
            for col in range(4):
                piece(x+(col-1.5)*span/4,y+88,z+257+row*55,span/4-3,90,53,
                      'Shale' if (row+col)%3 else 'Slate')
        radius = span*.33
        piece(x,y+26,z+327,2*radius,30,380,'Ink')
        for s in (-1,1):
            piece(x+s*radius*.48,y+5,z+330,radius*.85,14,330,'Velvet' if velvet else 'River')
            piece(x+s*radius,y-12,z+290,28,45,300,'Slate')
            # Cut voussoirs along two curved halves meeting at a pointed apex.
            def arch(t):
                return (x+s*radius*(1-t*t),z+435+195*t)
            for n in range(8):
                a,b = arch(n/8)
                c,d = arch((n+1)/8)
                piece((a+c)/2,y-16,(b+d)/2,math.hypot(c-a,d-b)+2,54,36,
                      'Paving' if n%2 else 'Slate',roll=math.degrees(math.atan2(d-b,c-a)))
        piece(x,y-18,z+371,15,33,420,'Brass')
        piece(x,y-24,z+490,62,32,62,'Brass',roll=45)
        piece(x,y-35,z+155,span*.68,95,32,'Ink')
        for i,h in enumerate((42,66,31,50,37)):
            cx = x+(i-2)*26
            piece(cx,y-53,z+171+h/2,16,16,h,'Paving','Cylinder')
            piece(cx,y-53,z+180+h,11,11,22,'Brass','Sphere')
        glow(x,y-105,z+275,velvet or k%2==0)

# Fan-backed throne recessed behind the relic, clear of the central approach.
for s in (-1,1):
    for i in range(5):
        piece(12900+s*(28+i*48),8640,1020-i*22,51,75,565-i*37,'Ink',roll=-s*(6+i*7))
    piece(12900+s*159,8510,855,53,245,190,'Brass')
piece(12900,8600,1030,265,58,482,'Velvet')
piece(12900,8480,799,280,224,95,'Velvet')
piece(12900,8560,1225,92,30,92,'Brass',roll=45)

sub = u.get_engine_subsystem(u.SubobjectDataSubsystem)
lib = u.SubobjectDataBlueprintFunctionLibrary
for (shape,material), transforms in batches.items():
    root = spawn(u.StaticMeshActor, shape+' '+material, u.Vector(0,0,0))
    parent = sub.k2_gather_subobject_data_for_instance(root)[0]
    handle, reason = sub.add_new_subobject(u.AddNewSubobjectParams(
        parent_handle=parent, new_class=u.InstancedStaticMeshComponent))
    comp = lib.get_object(lib.get_data(handle))
    assert comp, str(reason)
    comp.set_static_mesh(u.load_asset('/Engine/BasicShapes/'+shape))
    comp.set_material(0,u.load_asset('/Game/RTS/Keep/MI_HK_'+material))
    comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    comp.add_instances(transforms,False,True,False)
    assert comp.get_instance_count() == len(transforms)

# Lower the near parapets once, scaling their cap and trim about the local floor.
for a in actors.get_all_level_actors():
    if not a.get_actor_label().startswith('Parapet') or a.actor_has_tag('CastleCutaway'):
        continue
    p = a.get_actor_location()
    scale = a.get_actor_scale3d()
    for left,front,right,back,z in rooms:
        if left*200 <= p.x <= right*200 and abs(p.y-(front*200-78)) < 1 and scale.x > scale.y:
            p.z = z + (p.z-z)*.32
            scale.z *= .32
            a.set_actor_scale3d(scale)
            a.set_actor_location(p,False,True)
            a.set_editor_property('tags', list(a.tags)+['CastleCutaway'])
            break

assert floors() == before
assert level.save_current_level()
u.log('Arcades saved: %d instances' % sum(map(len,batches.values())))
