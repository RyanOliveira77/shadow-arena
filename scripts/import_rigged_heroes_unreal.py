"""Import staged rigged FBXs and save an isolated review catalog in Unreal Editor.
Only run on the art branch, with the project closed in other Editor instances.
No replacement or deletion of existing assets. Writes a success receipt last.
"""
import json
import runpy
from pathlib import Path
import unreal

ROOT=Path(unreal.Paths.project_dir()).resolve()
MANIFEST=ROOT/"ContentInbox"/"rigged_heroes_v1"/"manifest.json"
RECEIPT=ROOT/"Saved"/"ContentPipeline"/"rigged_import_result.json"
DEST="/Game/ShadowReborn/Characters/DA_HeroVisuals_RiggedReview"
CLIPS=("idle","walk","run","guard","basic_1","basic_2","basic_3","q","e","f","r","dodge","death")
CLASSES=("knight","fighter","assassin","mage","archer")

def get_one(paths, cls):
    found=[]
    for p in paths:
        obj=unreal.load_asset(p)
        if isinstance(obj, cls): found.append(obj)
    if len(found)!=1: raise RuntimeError("Expected one "+cls.__name__+": "+str(paths))
    return found[0]

def do_import(asset, skeleton=None):
    mesh_import=asset["kind"]=="skeletal_mesh"
    ui=unreal.FbxImportUI()
    ui.set_editor_property("automated_import_should_detect_type",False)
    kind=(unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh_import
          else unreal.FBXImportType.FBXIT_ANIMATION)
    ui.set_editor_property("mesh_type_to_import",kind)
    ui.set_editor_property("original_import_type",kind)
    ui.set_editor_property("import_as_skeletal",True)
    ui.set_editor_property("import_mesh",mesh_import)
    ui.set_editor_property("import_animations",not mesh_import)
    ui.set_editor_property("import_materials",mesh_import)
    ui.set_editor_property("import_textures",mesh_import)
    if skeleton is not None: ui.set_editor_property("skeleton",skeleton)
    task=unreal.AssetImportTask()
    for key,value in dict(filename=asset["resolved_file"],destination_path=asset["destination"],
                          automated=True,replace_existing=False,save=False,options=ui).items():
        task.set_editor_property(key,value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    paths=task.get_editor_property("imported_object_paths")
    if not paths: raise RuntimeError("Import failed: "+asset["id"])
    return get_one(paths,unreal.SkeletalMesh if mesh_import else unreal.AnimSequence)

def main():
    if RECEIPT.exists(): raise RuntimeError("Existing receipt; inspect the earlier import before retrying")
    pipe=runpy.run_path(str(ROOT/"scripts"/"content_pipeline.py"))
    manifest=pipe["read_manifest"](MANIFEST)
    assets={a["id"]:a for a in manifest["assets"]}
    if len(assets)!=70 or len(manifest["characters"])!=5: raise RuntimeError("Expected 5 meshes + 65 clips")
    by_id={p["id"]:p for p in manifest["characters"]}
    for id in CLASSES:
        p=by_id[id+"_rigged"]
        if set(p["animations"])!=set(CLIPS): raise RuntimeError("Missing clips "+id)
    if unreal.EditorAssetLibrary.does_asset_exist(DEST):
        raise RuntimeError("Catalog already exists: "+DEST)
    for asset in assets.values():
        if unreal.EditorAssetLibrary.does_directory_exist(asset["destination"]):
            raise RuntimeError("Destination exists: "+asset["destination"])
    meshes=[]
    animations=[]
    for id in CLASSES:
        p=by_id[id+"_rigged"]
        mesh=do_import(assets[p["mesh"]])
        skeleton=mesh.get_editor_property("skeleton")
        if not skeleton: raise RuntimeError("No skeleton "+id)
        meshes.append(mesh)
        for name in CLIPS:
            seq=do_import(assets[p["animations"][name]],skeleton)
            if seq.get_editor_property("skeleton")!=skeleton:
                raise RuntimeError("Wrong skeleton "+id+"/"+name)
            if seq.get_editor_property("enable_root_motion") or seq.get_play_length()<=0:
                raise RuntimeError("Invalid in-place clip "+id+"/"+name)
            animations.append(seq)
    helper=runpy.run_path(str(ROOT/"scripts"/"create_rigged_visual_catalog.py"))
    catalog=helper["create_review_catalog"]()
    if len(catalog.get_editor_property("classes"))!=5:
        raise RuntimeError("Incomplete catalog")
    for asset in assets.values():
        if not unreal.EditorAssetLibrary.save_directory(asset["destination"],only_if_is_dirty=False,recursive=True):
            raise RuntimeError("Save failed: "+asset["destination"])
    if not unreal.EditorAssetLibrary.save_loaded_asset(catalog,only_if_is_dirty=False):
        raise RuntimeError("Catalog save failed")
    RECEIPT.parent.mkdir(parents=True,exist_ok=True)
    result={"status":"imported_for_review","meshes":len(meshes),"animations":len(animations),
            "catalog":catalog.get_path_name(),"runtime_validated":False}
    RECEIPT.write_text(json.dumps(result,indent=2),encoding="utf-8")
    unreal.log("Shadow Reborn: 5 meshes and 65 clips saved for review. "+str(RECEIPT))

if __name__=="__main__":
    main()
