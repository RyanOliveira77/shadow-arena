"""Stage original modular GLB heroes as provisional rigged FBX assets.
Run in a fresh background Blender process. No third-party services.
Usage: blender --background --python-exit-code 1 --python scripts/stage_modular_heroes.py -- PATH_TO_EXTRACTED_PACKAGE
"""
import json
import sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import generate_knight as g
from modular_hero_combat import combat_frames

OUT = g.ROOT / "ContentInbox" / "modular_heroes_v3"

HEROES = {
    "knight": ("Cavaleiro", "Cavaleiro Negro", {"right_hand": "Equipamento_Espada_Direita", "left_hand": "Equipamento_Escudo", "alternate_left": "Equipamento_Espada_Esquerda"}),
    "fighter": ("Lutador", "Lutador", {"right_hand": "Peca_weapon_R", "left_hand": "Peca_weapon_L"}),
    "assassin": ("Assassino", "Assassino", {"right_hand": "Peca_weapon_R", "left_hand": "Peca_weapon_L"}),
    "mage": ("Mago", "Mago", {"right_hand": "Peca_weapon_R"}),
    "archer": ("Arqueiro", "Arqueiro", {"left_hand": "Peca_weapon_L", "quiver": "Peca_quiver"}),
}
RIGHTS = dict(creator="Shadow Reborn", license="Original procedural project artwork",
              source="modular hero GLB package", approved_for_project=True)

def import_meshes(path):
    before = set(bpy.data.objects)
    result = bpy.ops.import_scene.gltf(filepath=str(path))
    if "FINISHED" not in result:
        raise RuntimeError("Failed to import " + str(path))
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == "MESH"]
    if not meshes:
        raise RuntimeError("No geometry: " + str(path))
    # Bake world transforms before removing GLTF hierarchy.
    transforms = [(obj, obj.matrix_world.copy()) for obj in meshes]
    for o, world in transforms:
        o.data = o.data.copy()
        o.parent = None
        o.data.transform(world)
        if world.to_3x3().determinant() < 0:
            o.data.flip_normals()
        o.matrix_world = Matrix.Identity(4)
    for o in new:
        if o.type != "MESH":
            bpy.data.objects.remove(o, do_unlink=True)
    return meshes

def configure_rig():
    # GLB A-pose uses wider arms than the original knight generator.
    for side, s in (("r", 1), ("l", -1)):
        g.BONES.update({
            "upperarm_" + side: ((s*.245,0,1.44),(s*.42,0,1.19),"chest"),
            "forearm_" + side: ((s*.42,0,1.19),(s*.56,0,.99),"upperarm_" + side),
            "hand_" + side: ((s*.56,0,.99),(s*.605,-.015,.88),"forearm_" + side),
        })
    return g.make_rig()

def bind(obj):
    name = obj.name.lower()
    fixed = None
    if any(x in name for x in ("helmet", "head", "hood")): fixed = "head"
    elif any(x in name for x in ("cape", "cuirass", "torso", "mail_body")): fixed = "chest"
    elif any(x in name for x in ("waist", "belt", "sash", "skirt", "coat")): fixed = "pelvis"
    # Rigid plates attach by region; legs spanning the knee use a short blend.
    groups = {key: obj.vertex_groups.new(name=key) for key in g.BONES if key != "root"}
    for v in obj.data.vertices:
        x,y,z = v.co
        side = "r" if x >= 0 else "l"
        bone = fixed
        if bone is None:
            if "boot" in name: bone = "foot_" + side
            elif "glove" in name or "gauntlet" in name: bone = "hand_" + side
            elif "forearm" in name or "elbow" in name: bone = "forearm_" + side
            elif "upperarm" in name or "shoulder" in name: bone = "upperarm_" + side
            elif "thigh" in name: bone = "thigh_" + side
            elif "greave" in name or "knee" in name: bone = "shin_" + side
            elif "leg" in name:
                t = max(0., min(1., (z - .49) / .10))
                if t: groups["thigh_" + side].add([v.index], t, "REPLACE")
                if t < 1: groups["shin_" + side].add([v.index], 1-t, "REPLACE")
                continue
            else: bone = "pelvis" if z < 1.1 else "chest"
        groups[bone].add([v.index], 1., "REPLACE")

def stage_equipment(path, out, asset_id, role):
    meshes = import_meshes(path)
    pts = [v.co for obj in meshes for v in obj.data.vertices]
    # Approximate grip pivot; manually review offsets in editor.
    x = sum(v.x for v in pts) / len(pts)
    pivot = Vector((.605 if x >= 0 else -.605, -.015, .915))
    if role == "quiver":
        pivot = Vector((0, .19, 1.2))
    for obj in meshes:
        obj.data.transform(Matrix.Translation(-pivot))
    obj = g.join(meshes, "SM_SR_" + asset_id)
    g.export_fbx(out, [obj])
    # Restore the GLB mounting position in the editable scene after export.
    obj.location = pivot
    if role == "alternate_left":
        obj.hide_set(True)
        obj.hide_render = True
    return obj

def stage_animations(rig, hero_id, register):
    clips = {}
    keyframes = combat_frames(hero_id, g.frames())
    for clip, poses in keyframes.items():
        asset_id = f"{hero_id}_{clip}"
        path = OUT / (asset_id + ".fbx")
        g.animate(rig, asset_id, [(0, 0, {}), *poses])
        scene = bpy.context.scene
        scene.frame_start = poses[0][0]
        # Export reference transforms from the rest pose, outside the baked clip.
        scene.frame_set(0)
        g.export_fbx(path, [rig], animation=True, armature=True)
        register(asset_id, "animation", path)
        clips[clip] = asset_id

    # Keep actions in the .blend and restore the rest pose for equipment review.
    rig.animation_data_clear()
    g.reset_pose(rig)
    scene = bpy.context.scene
    scene.frame_start = 1
    scene.frame_end = keyframes["idle"][-1][0]
    scene.frame_set(1)
    return clips


def main():
    if not bpy.app.background:
        raise RuntimeError("Use background Blender; do not reset a working scene.")
    if "--" not in sys.argv or len(sys.argv[sys.argv.index("--")+1:]) != 1:
        raise ValueError("Supply exactly one extracted package directory after --")
    package = Path(sys.argv[sys.argv.index("--")+1]).resolve()
    # Complete preflight before creating staging outputs.
    for _, (folder, _, equipment) in HEROES.items():
        for file in [folder+"_Base", *equipment.values()]:
            path = package / folder / (file+".glb")
            if not path.is_file(): raise FileNotFoundError(path)
    if OUT.exists(): raise FileExistsError("Move previous staging folder aside: " + str(OUT))
    OUT.mkdir(parents=True)
    assets, characters = [], []
    def register(id, kind, path):
        assets.append(dict(RIGHTS, id=id, kind=kind, file=path.relative_to(g.ROOT/"ContentInbox").as_posix()))
    for id, (folder, display, equipment) in HEROES.items():
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.scene.unit_settings.system = "METRIC"
        bpy.context.scene.unit_settings.scale_length = 1.
        bpy.context.scene.render.fps = g.FPS
        rig = configure_rig()
        parts = import_meshes(package/folder/(folder+"_Base.glb"))
        for obj in parts: bind(obj)
        body = g.join(parts, "SK_SR_" + id)
        body.parent = rig
        mod = body.modifiers.new("Skeleton", "ARMATURE")
        mod.object = rig
        path = OUT/(id+"_mesh.fbx")
        g.export_fbx(path,[rig,body],armature=True)
        register(id+"_mesh","skeletal_mesh",path)
        profile = dict(RIGHTS,id=id+"_modular",name=display,mesh=id+"_mesh",
                       animations=stage_animations(rig, id, register))
        for role, filename in equipment.items():
            asset_id = id+"_"+role
            path = OUT/(asset_id+".fbx")
            stage_equipment(package/folder/(filename+".glb"),path,asset_id,role)
            register(asset_id,"static_mesh",path)
            if role in ("left_hand","right_hand"): profile[role] = asset_id
        characters.append(profile)
        # Preserve the editable rig and animation actions.
        bpy.ops.file.pack_all()
        g.select([rig])
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/(id+"_source.blend")))
    (OUT/"manifest.json").write_text(json.dumps(dict(schema=1,assets=assets,items=[],characters=characters),indent=2,ensure_ascii=False),encoding="utf-8")
    print("Staged",len(assets),"assets; no runtime catalog was changed. Review weights, pivots and animations.")

if __name__ == "__main__":
    main()
