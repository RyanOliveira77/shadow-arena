"""Create a review-only hero visual catalog from already imported FBXs.
Run in the Unreal Python console, outside PIE, after reviewing imports.
Does not overwrite an existing catalog, save it, or enable it in runtime.
"""
import unreal

HEROES={"knight":"KNIGHT","fighter":"FIGHTER","assassin":"ASSASSIN","mage":"MAGE","archer":"ARCHER"}
CLIPS={"idle":"IDLE","walk":"WALK","run":"RUN","guard":"GUARD","basic_1":"BASIC1","basic_2":"BASIC2",
       "basic_3":"BASIC3","q":"SKILL_Q","e":"SKILL_E","f":"SKILL_F","r":"SKILL_R","dodge":"DODGE","death":"DEATH"}
ROOT="/Game/ShadowReborn/Imported"
DEST="/Game/ShadowReborn/Characters"
NAME="DA_HeroVisuals_RiggedReview"

def one_asset(id,cls):
    paths=unreal.EditorAssetLibrary.list_assets(ROOT+"/"+id,recursive=True,include_folder=False)
    matches=[obj for p in paths if isinstance(obj:=unreal.load_asset(p),cls)]
    if len(matches)!=1: raise RuntimeError("Expected exactly one "+cls.__name__+" in "+id)
    return matches[0]

def enum_value(enum_cls, name):
    target=name.replace("_","").lower()
    for candidate in dir(enum_cls):
        if candidate.replace("_","").lower()==target:
            return getattr(enum_cls,candidate)
    raise RuntimeError("Missing reflected enum: "+enum_cls.__name__+"."+name)

def create_review_catalog():
    if unreal.EditorAssetLibrary.does_asset_exist(DEST+"/"+NAME):
        raise RuntimeError("Review catalog already exists; will not replace")
    profiles=[]
    for id,class_name in HEROES.items():
        mesh=one_asset(id+"_rigged_mesh",unreal.SkeletalMesh)
        skeleton=mesh.get_editor_property("skeleton")
        if not skeleton: raise RuntimeError("Missing skeleton: "+id)
        clips={}
        for clip,enum_name in CLIPS.items():
            seq=one_asset(id+"_rigged_"+clip,unreal.AnimSequence)
            if seq.get_editor_property("skeleton")!=skeleton:
                raise RuntimeError("Mismatched skeleton: "+id+" "+clip)
            if seq.get_editor_property("enable_root_motion"):
                raise RuntimeError("Root motion must be disabled: "+id+" "+clip)
            entry=unreal.ShadowVisualAnimation()
            entry.set_editor_property("sequence",seq)
            entry.set_editor_property("impact_phase",0.5)
            clips[enum_value(unreal.ShadowVisualClip,enum_name)]=entry
        profile=unreal.ShadowClassVisual()
        profile.set_editor_property("hero_class",enum_value(unreal.ShadowHeroClass,class_name))
        profile.set_editor_property("mesh",mesh)
        profile.set_editor_property("clips",clips)
        profiles.append(profile)
    factory=unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class",unreal.ShadowHeroVisualCatalog)
    catalog=unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME,DEST,unreal.ShadowHeroVisualCatalog,factory)
    if not catalog: raise RuntimeError("Catalog creation failed")
    catalog.set_editor_property("classes",profiles)
    unreal.log("Review catalog created but not saved or enabled. Check offsets, materials, clips, sockets and FPS.")
    return catalog

