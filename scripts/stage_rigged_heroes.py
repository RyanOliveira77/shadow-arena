"""Convert the supplied rigged GLBs into local FBX staging for Shadow Reborn.
Blender 4.2 LTS, background only. Does not modify Unreal Content.
Usage: blender --background --python-exit-code 1 --python scripts/stage_rigged_heroes.py -- <extracted ShadowReborn_Rigged directory>
"""
import argparse
import json
import struct
import sys
import tempfile
from pathlib import Path
import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
import generate_knight as g

OUT = g.ROOT / "ContentInbox" / "rigged_heroes_v1"
CLIPS = ("idle","walk","run","guard","basic_1","basic_2","basic_3","q","e","f","r","dodge","death")
HEROES = {
    "knight": ("Cavaleiro","Guardiao"),
    "fighter": ("Lutador","Equipado"),
    "assassin": ("Assassino","Equipado"),
    "mage": ("Mago","Equipado"),
    "archer": ("Arqueiro","Equipado"),
}
RIGHTS = dict(creator="Shadow Reborn", license="Original project-generated artwork",
              source="ShadowReborn_Rigged GLB package", approved_for_project=True)

def parse_glb(path):
    raw = path.read_bytes()
    magic, version, length = struct.unpack_from("<4sII", raw)
    if (magic, version, length) != (b"glTF", 2, len(raw)):
        raise ValueError("Invalid GLB: " + str(path))
    size, typ = struct.unpack_from("<I4s", raw, 12)
    if typ != b"JSON": raise ValueError("Missing JSON")
    return json.loads(raw[20:20+size]), raw[20+size:]

def filtered_glb(path, data, chunks, clip=None):
    j = dict(data)
    j["animations"] = [a for a in data["animations"] if a["name"] == clip]
    if clip and len(j["animations"]) != 1: raise ValueError("Missing clip " + clip)
    raw = json.dumps(j, separators=(",",":")).encode("utf-8")
    raw += b" " * (-len(raw) % 4)
    path.write_bytes(struct.pack("<4sII", b"glTF", 2, 20+len(raw)+len(chunks)) +
                     struct.pack("<I4s", len(raw), b"JSON") + raw + chunks)

def load(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    scene.render.fps = 30
    if "FINISHED" not in bpy.ops.import_scene.gltf(filepath=str(path)):
        raise RuntimeError("GLB import failed")
    rigs = [o for o in scene.objects if o.type == "ARMATURE"]
    if len(rigs) != 1 or len(rigs[0].data.bones) != 18:
        raise RuntimeError("Expected one 18-bone rig")
    rig = rigs[0]
    meshes = [o for o in scene.objects if o.type == "MESH"]
    if not meshes: raise RuntimeError("Missing mesh")
    return rig, meshes

def skeleton_signature(rig):
    return tuple(sorted((b.name, b.parent.name if b.parent else "",
                         tuple(round(x, 5) for row in b.matrix_local for x in row))
                        for b in rig.data.bones))

def activate_single_clip(rig):
    ad = rig.animation_data
    if ad is None: raise RuntimeError("Missing animation data")
    actions = {s.action for t in ad.nla_tracks for s in t.strips if s.action}
    if ad.action: actions.add(ad.action)
    if len(actions) != 1: raise RuntimeError("Expected exactly one animation action")
    action = actions.pop()
    for t in list(ad.nla_tracks): ad.nla_tracks.remove(t)
    ad.action = action
    start, end = action.frame_range
    if end <= start: raise RuntimeError("Empty animation")
    scene = bpy.context.scene
    scene.frame_start = int(start)
    scene.frame_end = int(end + .9999)
    scene.frame_set(scene.frame_start)
    bpy.context.view_layer.update()

def main():
    if not bpy.app.background:
        raise RuntimeError("Only use background Blender")
    if "--" not in sys.argv:
        raise ValueError("Supply extracted package path after --")
    parser = argparse.ArgumentParser()
    parser.add_argument("package", type=Path)
    parser.add_argument("--knight", choices=("Guardiao","Duelista"), default="Guardiao")
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    root = args.package.resolve()
    HEROES["knight"] = ("Cavaleiro",args.knight)
    specs = {}
    for id, (name, variant) in HEROES.items():
        p = root/name/(name+"_"+variant+"_Rig.glb")
        data,chunks = parse_glb(p)
        if len(data["skins"]) != 1 or len(data["skins"][0]["joints"]) != 18:
            raise ValueError("Unexpected skin: " + str(p))
        if set(a["name"] for a in data["animations"]) != set(CLIPS):
            raise ValueError("Incomplete clips: " + str(p))
        specs[id] = (name, data, chunks)
    if OUT.exists(): raise FileExistsError("Move previous staging aside: " + str(OUT))
    OUT.mkdir(parents=True)
    assets, characters = [], []
    def register(id,kind,path):
        assets.append(dict(RIGHTS,id=id,kind=kind,file=path.relative_to(g.ROOT/"ContentInbox").as_posix()))
    with tempfile.TemporaryDirectory(prefix="sr_rigged_") as tmp:
        temp = Path(tmp)/"single.glb"
        for id,(name,data,chunks) in specs.items():
            filtered_glb(temp,data,chunks)
            rig, meshes = load(temp)
            signature = skeleton_signature(rig)
            # Keep equipment as separate skinned objects in the editable source.
            bpy.ops.wm.save_as_mainfile(filepath=str(OUT/(id+"_source.blend")))
            # Export the full equipped rig; do not also attach duplicate static weapons.
            path=OUT/(id+"_rigged_mesh.fbx")
            g.export_fbx(path,[rig,*meshes],armature=True)
            register(id+"_rigged_mesh","skeletal_mesh",path)
            profile=dict(RIGHTS,id=id+"_rigged",name=name,mesh=id+"_rigged_mesh",animations={})
            for clip in CLIPS:
                filtered_glb(temp,data,chunks,clip)
                rig,_=load(temp)
                if skeleton_signature(rig)!=signature: raise RuntimeError("Skeleton mismatch "+id+" "+clip)
                activate_single_clip(rig)
                asset_id=id+"_rigged_"+clip
                path=OUT/(asset_id+".fbx")
                g.export_fbx(path,[rig],animation=True,armature=True)
                register(asset_id,"animation",path)
                profile["animations"][clip]=asset_id
            characters.append(profile)
    (OUT/"manifest.json").write_text(json.dumps(dict(schema=1,assets=assets,items=[],characters=characters),indent=2),encoding="utf-8")
    print("Created",len(assets),"FBX files; review all assets before enabling catalog.")

if __name__ == "__main__":
    main()
