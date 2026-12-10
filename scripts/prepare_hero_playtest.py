"""Validate the modular hero pack, or import it from the Unreal Python console."""

import argparse
from pathlib import Path

from content_pipeline import INBOX, read_manifest

MANIFEST = INBOX / "modular_heroes_v3" / "manifest.json"
ROOT = "/Game/ShadowReborn/Characters/Playtest"
CLASSES = {
    "knight": "KNIGHT",
    "fighter": "FIGHTER",
    "assassin": "ASSASSIN",
    "mage": "MAGE",
    "archer": "ARCHER",
}
CLIPS = {
    "idle": "IDLE", "walk": "WALK", "run": "RUN", "guard": "GUARD",
    "basic_1": "BASIC1", "basic_2": "BASIC2", "basic_3": "BASIC3",
    "q": "SKILL_Q", "e": "SKILL_E", "f": "SKILL_F", "r": "SKILL_R",
    "dodge": "DODGE", "death": "DEATH",
}
VARIANT_SWORD = "knight_alternate_left"


def validate_plan(manifest=MANIFEST):
    data = read_manifest(manifest)
    assets = {asset["id"]: asset for asset in data["assets"]}
    profiles = {profile["id"]: profile for profile in data["characters"]}
    expected = {hero + "_modular" for hero in CLASSES}
    if set(profiles) != expected:
        raise ValueError("Expected exactly the five modular hero profiles.")
    if assets.get(VARIANT_SWORD, {}).get("kind") != "static_mesh":
        raise ValueError("Missing Duelista left-hand sword.")

    owners = {}
    for hero in CLASSES:
        profile = profiles[hero + "_modular"]
        if set(profile["animations"]) != set(CLIPS):
            raise ValueError("Incomplete animation set: " + hero)
        for asset_id in profile["animations"].values():
            if asset_id in owners:
                raise ValueError("Animation assigned more than once: " + asset_id)
            owners[asset_id] = profile["mesh"]
    if set(owners) != {key for key, asset in assets.items() if asset["kind"] == "animation"}:
        raise ValueError("Every animation must be assigned to a hero.")
    return data, profiles, owners


def import_fbx(unreal, tools, asset, skeleton=None):
    kind = asset["kind"]
    is_animation = kind == "animation"
    is_skeletal = kind != "static_mesh"
    import_types = {
        "static_mesh": unreal.FBXImportType.FBXIT_STATIC_MESH,
        "skeletal_mesh": unreal.FBXImportType.FBXIT_SKELETAL_MESH,
        "animation": unreal.FBXImportType.FBXIT_ANIMATION,
    }
    options = unreal.FbxImportUI()
    options.set_editor_properties({
        "automated_import_should_detect_type": False,
        "mesh_type_to_import": import_types[kind],
        "import_as_skeletal": is_skeletal,
        "import_mesh": not is_animation,
        "import_animations": is_animation,
        "import_materials": not is_animation,
        "import_textures": not is_animation,
        "create_physics_asset": False,
    })
    if is_animation:
        options.set_editor_property("skeleton", skeleton)
    task = unreal.AssetImportTask()
    task.set_editor_properties({
        "factory": unreal.FbxFactory(),
        "options": options,
        "filename": asset["resolved_file"],
        "destination_path": ROOT + "/Assets/" + asset["id"],
        "automated": True,
        "replace_existing": False,
        "save": False,
    })
    tools.import_asset_tasks([task])
    expected = {"static_mesh": unreal.StaticMesh, "skeletal_mesh": unreal.SkeletalMesh,
                "animation": unreal.AnimSequence}[kind]
    results = [obj for obj in task.get_objects() if isinstance(obj, expected)]
    if len(results) != 1:
        raise RuntimeError("Expected exactly one " + kind + " for " + asset["id"])
    result = results[0]
    if is_animation:
        if result.get_editor_property("skeleton") != skeleton or result.get_play_length() <= 0.0:
            raise RuntimeError("Invalid skeleton or sequence length: " + asset["id"])
        result.set_editor_property("enable_root_motion", False)
    return result


def make_attachment(unreal, mesh, bone):
    attachment = unreal.ShadowVisualAttachment()
    attachment.set_editor_properties({"mesh": mesh, "socket": unreal.Name(bone)})
    return attachment


def clip_enum(unreal, name):
    enum = unreal.ShadowVisualClip
    if hasattr(enum, name):
        return getattr(enum, name)
    if name.startswith("BASIC"):
        return getattr(enum, "BASIC_" + name[-1])
    return getattr(enum, name.replace("SKILL_", "SKILL"))


def make_profiles(unreal, profiles, imported, duelista):
    result = []
    for hero, hero_class in CLASSES.items():
        source = profiles[hero + "_modular"]
        clips = {}
        for key, asset_id in source["animations"].items():
            clip = unreal.ShadowVisualAnimation()
            clip.set_editor_properties({"sequence": imported[asset_id], "impact_phase": .5})
            clips[clip_enum(unreal, CLIPS[key])] = clip
        profile = unreal.ShadowClassVisual()
        profile.set_editor_properties({
            "hero_class": getattr(unreal.ShadowHeroClass, hero_class),
            "mesh": imported[source["mesh"]],
            "clips": clips,
        })
        for side, bone in (("right_hand", "hand_r"), ("left_hand", "hand_l")):
            asset_id = source.get(side)
            if duelista and hero == "knight" and side == "left_hand":
                asset_id = VARIANT_SWORD
            if asset_id:
                profile.set_editor_property(side, make_attachment(unreal, imported[asset_id], bone))
        result.append(profile)
    return result


def import_playtest(manifest=MANIFEST):
    """Create unsaved, isolated playtest assets in the open Unreal Editor."""
    import unreal

    data, profiles, owners = validate_plan(manifest)
    if unreal.EditorAssetLibrary.does_directory_exist(ROOT):
        raise RuntimeError("Playtest folder already exists. Review or rename it before a new import.")
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    catalog_class = unreal.ShadowHeroVisualCatalog
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", catalog_class)
    imported = {}

    order = {"skeletal_mesh": 0, "static_mesh": 1, "animation": 2}
    for asset in sorted(data["assets"], key=lambda entry: order[entry["kind"]]):
        asset_id = asset["id"]
        skeleton = None
        if asset_id in owners:
            skeleton = imported[owners[asset_id]].get_editor_property("skeleton")
            if skeleton is None:
                raise RuntimeError("Missing skeleton for " + asset_id)
        imported[asset_id] = import_fbx(unreal, tools, asset, skeleton)

    for name, duelista in (("DA_HeroVisuals_Guardiao", False), ("DA_HeroVisuals_Duelista", True)):
        catalog = tools.create_asset(name, ROOT, catalog_class, factory)
        if catalog is None:
            raise RuntimeError("Could not create catalog: " + name)
        catalog.set_editor_property("classes", make_profiles(unreal, profiles, imported, duelista))
        unreal.log("Created for review: " + catalog.get_path_name())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=MANIFEST)
    plan, profiles, owners = validate_plan(parser.parse_args().manifest)
    print(f"Plan validated: {len(profiles)} heroes, {len(owners)} clips, "
          f"{len(plan['assets'])} assets. Unreal import has not run.")
