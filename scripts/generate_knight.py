"""Generate an original, low-poly armoured knight and in-place FBX clips.
Run only in a fresh background Blender 4.2 LTS process. No external assets.
"""
import json
import math
from pathlib import Path
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ContentInbox" / "knight_original_v1"
FPS = 30
RIGHTS = dict(creator="Shadow Reborn", license="Original project-generated artwork",
              source="scripts/generate_knight.py", approved_for_project=True)

# Bone positions in metres, face -Y, Z up. Rigid armour plates are bound
# explicitly to bones; no automatic weighting or third-party rig is needed.
BONES = {
    "root": ((0,0,0),(0,0,.16),None),
    "pelvis": ((0,0,.94),(0,0,1.08),"root"),
    "spine": ((0,0,1.08),(0,0,1.30),"pelvis"),
    "chest": ((0,0,1.30),(0,0,1.50),"spine"),
    "neck": ((0,0,1.50),(0,0,1.59),"chest"),
    "head": ((0,0,1.59),(0,0,1.82),"neck"),
}
for side, sign in (("r",1),("l",-1)):
    BONES.update({
        "upperarm_"+side: ((sign*.26,0,1.46),(sign*.34,0,1.18),"chest"),
        "forearm_"+side: ((sign*.34,0,1.18),(sign*.37,0,.93),"upperarm_"+side),
        "hand_"+side: ((sign*.37,0,.93),(sign*.37,0,.82),"forearm_"+side),
        "thigh_"+side: ((sign*.13,0,.94),(sign*.15,0,.54),"pelvis"),
        "shin_"+side: ((sign*.15,0,.54),(sign*.15,0,.13),"thigh_"+side),
        "foot_"+side: ((sign*.15,0,.13),(sign*.15,-.19,.08),"shin_"+side),
    })

def material(name, color, metallic, roughness):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color,1)
    mat.use_nodes = True
    node = mat.node_tree.nodes.get("Principled BSDF")
    node.inputs["Base Color"].default_value = (*color,1)
    node.inputs["Metallic"].default_value = metallic
    node.inputs["Roughness"].default_value = roughness
    return mat

def select(objects):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]

def shape(name, center, dimensions, mat, parts, bone=None, rounded=False, bevel=.015):
    if rounded:
        bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, location=center)
    else:
        bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    obj = bpy.context.object
    obj.name = name
    # dimensions rather than raw scale also accounts for the sphere diameter.
    obj.dimensions = dimensions
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(mat)
    if not rounded and bevel:
        mod = obj.modifiers.new("Plate bevel", "BEVEL")
        mod.width = bevel
        mod.segments = 2
        bpy.ops.object.modifier_apply(modifier=mod.name)
    if bone:
        group = obj.vertex_groups.new(name=bone)
        group.add(list(range(len(obj.data.vertices))), 1.0, "REPLACE")
    parts.append(obj)
    return obj

def join(parts, name):
    select(parts)
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = name
    obj.data.name = name
    # Shared pivot at ground for body, grip for equipment.
    bpy.context.scene.cursor.location = (0,0,0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    return obj

def make_rig():
    arm = bpy.data.armatures.new("SR_KnightSkeleton")
    rig = bpy.data.objects.new("Armature",arm)
    bpy.context.collection.objects.link(rig)
    select([rig])
    bpy.ops.object.mode_set(mode="EDIT")
    for name,(head,tail,parent) in BONES.items():
        bone = arm.edit_bones.new(name)
        bone.head, bone.tail = head,tail
        if parent:
            bone.parent = arm.edit_bones[parent]
    bpy.ops.object.mode_set(mode="OBJECT")
    for bone in rig.pose.bones:
        bone.rotation_mode = "XYZ"
    return rig

def make_body(rig, mats):
    steel, dark, gold, blue, leather = mats
    parts = []
    def box(n,p,s,m,b,round=False,bevel=.012):
        return shape(n,p,s,m,parts,b,round,bevel)
    box("Tabard", (0,0,1.18),(.42,.28,.49),blue,"spine")
    box("Breastplate",(0,-.027,1.37),(.50,.33,.34),steel,"chest",True)
    box("Backplate",(0,.10,1.35),(.43,.18,.32),dark,"chest",True)
    box("Gorget",(0,0,1.51),(.28,.26,.12),dark,"neck",True)
    box("Hip armour",(0,0,.98),(.47,.29,.20),dark,"pelvis")
    box("Belt",(0,-.012,1.10),(.48,.32,.075),leather,"pelvis")
    box("Buckle",(0,-.183,1.10),(.105,.035,.09),gold,"pelvis")
    box("Helmet",(0,0,1.70),(.29,.30,.31),steel,"head",True)
    box("Visor",(0,-.135,1.69),(.245,.08,.14),dark,"head")
    box("Eye slit",(0,-.18,1.72),(.185,.012,.023),leather,"head",False,.002)
    box("Crest",(0,.005,1.835),(.055,.23,.06),gold,"head")
    box("Cloth banner",(0,.16,1.13),(.32,.045,.55),blue,"chest")
    for sign,side in ((1,"r"),(-1,"l")):
        box("Pauldron_"+side,(sign*.28,0,1.44),(.26,.32,.23),steel,"upperarm_"+side,True)
        box("Shoulder trim_"+side,(sign*.33,-.018,1.49),(.16,.30,.07),gold,"upperarm_"+side)
        box("Arm sleeve_"+side,(sign*.31,0,1.32),(.15,.18,.26),blue,"upperarm_"+side)
        box("Elbow_"+side,(sign*.34,0,1.18),(.19,.19,.16),dark,"forearm_"+side,True)
        box("Vambrace_"+side,(sign*.36,0,1.06),(.18,.20,.22),steel,"forearm_"+side)
        box("Gauntlet_"+side,(sign*.37,0,.88),(.145,.19,.16),dark,"hand_"+side)
        box("Tasset_"+side,(sign*.15,-.13,.93),(.21,.095,.23),steel,"thigh_"+side)
        box("Cuisses_"+side,(sign*.14,0,.74),(.21,.23,.35),leather,"thigh_"+side)
        box("Knee_"+side,(sign*.15,-.075,.54),(.23,.20,.19),steel,"shin_"+side,True)
        box("Greave_"+side,(sign*.15,0,.34),(.19,.21,.35),steel,"shin_"+side)
        box("Boot_"+side,(sign*.15,-.068,.08),(.22,.35,.16),dark,"foot_"+side)
        box("Toe_"+side,(sign*.15,-.19,.085),(.215,.14,.14),steel,"foot_"+side)
    mesh = join(parts,"SK_SR_Knight")
    mesh.parent = rig
    mod = mesh.modifiers.new("Skeleton","ARMATURE")
    mod.object = rig
    return mesh

def make_equipment(mats):
    steel,dark,gold,blue,leather = mats
    parts = []
    # Grip at origin, blade along local +Y; adjust socket offset after import.
    shape("Blade",(0,.39,0),(.085,.75,.035),steel,parts,bevel=.012)
    tip = shape("Point",(0,.78,0),(.055,.13,.028),steel,parts,bevel=.012)
    shape("Fuller",(0,.40,.019),(.018,.58,.006),dark,parts,bevel=.002)
    shape("Guard",(0,.065,0),(.28,.055,.06),gold,parts)
    shape("Grip",(0,-.065,0),(.055,.22,.055),leather,parts)
    shape("Pommel",(0,-.20,0),(.10,.075,.075),gold,parts,rounded=True)
    sword = join(parts,"SM_SR_Sword")
    parts=[]
    shape("Shield body",(0,.10,0),(.46,.65,.10),dark,parts,bevel=.035)
    shape("Shield plate",(0,.10,.05),(.40,.58,.06),blue,parts,bevel=.025)
    shape("Vertical trim",(0,.10,.09),(.065,.53,.025),gold,parts,bevel=.007)
    shape("Horizontal trim",(0,.10,.09),(.35,.055,.025),gold,parts,bevel=.007)
    shape("Boss",(0,.10,.12),(.15,.15,.09),steel,parts,rounded=True)
    shield=join(parts,"SM_SR_Shield")
    return sword,shield

def export_fbx(file, objects, animation=False, armature=False):
    select(objects)
    result=bpy.ops.export_scene.fbx(filepath=str(file),use_selection=True,
        object_types={"ARMATURE","MESH"} if armature else {"MESH"},
        axis_forward="-Y",axis_up="Z",apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS",add_leaf_bones=False,
        bake_anim=animation,bake_anim_use_all_bones=True,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,bake_anim_force_startend_keying=True,
        bake_anim_simplify_factor=0.0)
    if "FINISHED" not in result or not file.is_file() or file.stat().st_size==0:
        raise RuntimeError("Export failed: "+str(file))

# Pose rotations in bone-local Euler degrees. For vertical torso bones,
# X is forward tilt, Y twist; rigid arm plates move with local joint axes.
# Each entry: frame, pelvis local Y offset (height), bone rotation map.
def frames():
    neutral={}
    guard={"upperarm_r":(-38,0,-15),"forearm_r":(-65,0,0),
           "upperarm_l":(-48,0,18),"forearm_l":(-80,0,0),"chest":(5,0,0)}
    def gait(angle, bend, swing):
        return {"thigh_r":(angle,0,0),"thigh_l":(-angle,0,0),
                "shin_r":(max(0,-angle)*.55+bend,0,0),"shin_l":(max(0,angle)*.55+bend,0,0),
                "upperarm_r":(-angle*swing,0,-8),"upperarm_l":(angle*swing,0,8),
                "forearm_r":(-22,0,0),"forearm_l":(-26,0,0),"chest":(bend*.5,0,0)}
    def attack(prep,hit,n=24):
        return [(1,0,guard),(max(2,int(n*.30)), -.025,prep),
                (1+int(n*.5),-.06,hit),(n,-.015,guard),(n+1,0,neutral)]
    return {
        "idle":[(1,0,neutral),(31,.012,{"chest":(2,0,0)}),(61,0,neutral)],
        "walk":[(1,0,gait(28,4,.65)),(9,.025,gait(0,9,.65)),(17,0,gait(-28,4,.65)),
                (25,.025,gait(0,9,.65)),(33,0,gait(28,4,.65))],
        "run":[(1,-.035,gait(49,10,.8)),(6,.035,gait(0,30,.8)),(11,-.035,gait(-49,10,.8)),
               (16,.035,gait(0,30,.8)),(21,-.035,gait(49,10,.8))],
        "guard":[(1,-.045,guard),(21,-.035,guard),(41,-.045,guard)],
        "basic_1":attack({"chest":(0,-35,0),"upperarm_r":(-35,-55,-60),"forearm_r":(-55,0,0)},
                         {"chest":(12,40,0),"upperarm_r":(-75,35,35),"forearm_r":(-12,0,0)}),
        "basic_2":attack({"chest":(0,38,0),"upperarm_r":(-30,45,45),"forearm_r":(-75,0,0)},
                         {"chest":(10,-40,0),"upperarm_r":(-70,-30,-45),"forearm_r":(-10,0,0)}),
        "basic_3":attack({"chest":(-15,0,0),"upperarm_r":(-145,0,-15),"forearm_r":(-35,0,0)},
                         {"chest":(25,0,0),"upperarm_r":(-65,0,-10),"forearm_r":(-5,0,0)},32),
        "q":attack({"chest":(-8,-50,0),"upperarm_r":(-40,-65,-55),"forearm_r":(-80,0,0)},
                   {"chest":(15,55,0),"upperarm_r":(-95,35,25),"forearm_r":(-8,0,0)},30),
        "e":attack({"chest":(8,0,0),"upperarm_r":(-45,0,-15),"forearm_r":(-75,0,0),"thigh_r":(-30,0,0)},
                   {"chest":(25,0,0),"upperarm_r":(-90,0,-5),"forearm_r":(-3,0,0),"thigh_r":(-48,0,0),"thigh_l":(30,0,0)},26),
        "f":attack({"chest":(-5,-15,0),"upperarm_l":(-35,0,25),"forearm_l":(-90,0,0)},
                   {"chest":(20,20,0),"upperarm_l":(-100,0,10),"forearm_l":(-8,0,0)},26),
        "r":attack({"chest":(-10,-65,0),"upperarm_r":(-80,-40,-80),"upperarm_l":(-60,0,45)},
                   {"chest":(20,65,0),"upperarm_r":(-100,40,50),"upperarm_l":(-60,0,25)},42),
        "dodge":[(1,0,neutral),(5,-.28,{"pelvis":(55,0,0),"thigh_r":(-70,0,0),"thigh_l":(-70,0,0),"shin_r":(95,0,0),"shin_l":(95,0,0)}),
                 (11,-.45,{"pelvis":(180,0,0),"thigh_r":(-70,0,0),"thigh_l":(-70,0,0),"shin_r":(110,0,0),"shin_l":(110,0,0)}),
                 (17,-.22,{"pelvis":(305,0,0),"thigh_r":(-40,0,0),"thigh_l":(-40,0,0)}),
                 (21,0,{"pelvis":(360,0,0)})],
        "death":[(1,0,neutral),(12,-.15,{"pelvis":(-25,0,0),"thigh_r":(-30,0,0),"shin_r":(70,0,0)}),
                 (36,-.73,{"pelvis":(-90,0,0),"upperarm_r":(10,0,-30),"upperarm_l":(10,0,30)})],
    }

def reset_pose(rig):
    for bone in rig.pose.bones:
        bone.location=(0,0,0)
        bone.rotation_euler=(0,0,0)
        bone.scale=(1,1,1)

def animate(rig,name,keys):
    rig.animation_data_clear()
    reset_pose(rig)
    action=bpy.data.actions.new("AN_SR_"+name)
    action.use_fake_user=True
    rig.animation_data_create().action=action
    for frame,height,rotations in keys:
        for bone in rig.pose.bones:
            bone.rotation_euler=tuple(math.radians(v) for v in rotations.get(bone.name,(0,0,0)))
            bone.location=(0,height,0) if bone.name=="pelvis" else (0,0,0)
            bone.keyframe_insert(data_path="rotation_euler",frame=frame)
            bone.keyframe_insert(data_path="location",frame=frame)
    scene=bpy.context.scene
    scene.frame_start=1
    scene.frame_end=keys[-1][0]
    scene.frame_set(1)
    bpy.context.view_layer.update()
    return action

def main():
    if not bpy.app.background:
        raise RuntimeError("Run with --background; never reset an open working scene.")
    if OUT.exists():
        raise FileExistsError("Output already exists; move it aside before regenerating: "+str(OUT))
    OUT.mkdir(parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system="METRIC"
    scene.unit_settings.scale_length=1.0
    scene.render.fps=FPS
    mats=[material("SR Steel",(.31,.38,.46),.85,.31),
          material("SR Dark Iron",(.065,.078,.095),.75,.45),
          material("SR Brass",(.48,.27,.065),.75,.37),
          material("SR Midnight Cloth",(.035,.085,.19),0,.86),
          material("SR Leather",(.075,.038,.025),0,.9)]
    rig=make_rig()
    body=make_body(rig,mats)
    sword,shield=make_equipment(mats)
    assets=[]
    def register(id,kind,filename):
        assets.append(dict(RIGHTS,id=id,kind=kind,file="knight_original_v1/"+filename))
    export_fbx(OUT/"knight.fbx",[rig,body],armature=True)
    register("knight_mesh","skeletal_mesh","knight.fbx")
    for id,obj in (("knight_sword",sword),("knight_shield",shield)):
        export_fbx(OUT/(id+".fbx"),[obj])
        register(id,"static_mesh",id+".fbx")
    clips={}
    idle=None
    for name,keys in frames().items():
        action=animate(rig,name,keys)
        if name=="idle":
            idle=action
        file="knight_"+name+".fbx"
        export_fbx(OUT/file,[rig],animation=True,armature=True)
        id="knight_"+name
        register(id,"animation",file)
        clips[name]=id
    if len(clips)!=13:
        raise RuntimeError("Incomplete clip set")
    rig.animation_data.action=idle
    scene.frame_start,scene.frame_end=1,61
    scene.frame_set(1)
    sword.location=(1.0,0,.7)
    shield.location=(-1.0,0,.7)
    select([rig])
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"knight_source.blend"))
    manifest={"schema":1,"assets":assets,"items":[],
              "characters":[dict(RIGHTS,id="knight_original",name="Cavaleiro das Cinzas",
                  mesh="knight_mesh",animations=clips,
                  right_hand="knight_sword",left_hand="knight_shield")]}
    (OUT/"manifest.json").write_text(json.dumps(manifest,indent=2),encoding="utf-8")
    print("Created",len(assets),"FBX files, editable .blend and manifest at",OUT)

if __name__=="__main__":
    main()
