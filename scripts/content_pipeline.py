"""Original Shadow Reborn development-only content intake. Python 3.10+."""
import argparse
import csv
import json
import math
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INBOX = ROOT / "ContentInbox"
DEST = ROOT / "Saved" / "ContentPipeline"
ID = re.compile(r"[a-z][a-z0-9_]{0,47}")
KINDS = {"texture": {".png", ".tga"}, "static_mesh": {".fbx", ".obj"},
         "skeletal_mesh": {".fbx"}, "animation": {".fbx"}}
STATS = {"attack_percent": (0, 200), "critical_percent": (0, 60),
         "critical_damage_percent": (0, 200), "armor": (0, 1000),
         "reduction_percent": (0, 65), "bonus_hp": (0, 1000)}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def identifier(value):
    require(isinstance(value, str) and ID.fullmatch(value), "Invalid identifier")
    return value


def provenance(entry):
    for key in ("creator", "license", "source"):
        require(isinstance(entry.get(key), str) and 0 < len(entry[key].strip()) <= 1024,
                "Missing provenance: " + key)
    require(entry.get("approved_for_project") is True, "Explicit rights approval required")


def read_manifest(path, inbox=INBOX):
    path = Path(path)
    require(path.stat().st_size <= 2_000_000, "Manifest too large")
    data = json.loads(path.read_text(encoding="utf-8"))
    require(isinstance(data, dict) and type(data.get("schema")) is int and data["schema"] == 1, "Unsupported schema")
    for key in ("assets", "items", "characters"):
        require(isinstance(data.get(key), list) and len(data[key]) <= 500,
                "Invalid list: " + key)
    seen = set()
    for group in ("assets", "items", "characters"):
        for entry in data[group]:
            require(isinstance(entry, dict), "Entry must be an object")
            key = identifier(entry.get("id"))
            require(key not in seen, "Duplicate ID: " + key)
            seen.add(key)
            provenance(entry)
    inbox = Path(inbox).resolve()
    assets = {}
    for entry in data["assets"]:
        kind = entry.get("kind")
        require(isinstance(kind, str) and kind in KINDS, "Unknown asset kind")
        require(isinstance(entry.get("file"), str), "Missing filename")
        require("\\x00" not in entry["file"], "Invalid filename")
        relative = Path(entry["file"])
        require(not relative.is_absolute() and ".." not in relative.parts and
                not relative.drive and not relative.anchor, "Unsafe asset path")
        source = (inbox / relative).resolve()
        require(source.is_relative_to(inbox) and source.is_file(), "Asset outside inbox or missing")
        require(source.suffix.lower() in KINDS[kind], "Wrong file extension")
        require(0 < source.stat().st_size <= 512 * 1024 * 1024, "Asset size outside limits")
        entry["resolved_file"] = str(source)
        entry["destination"] = "/Game/ShadowReborn/Imported/" + entry["id"]
        assets[entry["id"]] = kind
    for entry in data["items"]:
        require(entry.get("kind") in ("weapon", "armor", "consumable"), "Invalid item kind")
        require(type(entry.get("tier")) is int and 1 <= entry["tier"] <= 5, "Invalid rarity")
        require(isinstance(entry.get("name"), str) and 0 < len(entry["name"]) <= 80, "Invalid item name")
        require(not entry["name"].lstrip().startswith(("=", "+", "-", "@")) and
                not any(ord(c) < 32 for c in entry["name"]), "Unsafe CSV name")
        stats = entry.get("stats")
        require(isinstance(stats, dict) and set(stats) <= set(STATS), "Unknown attribute")
        for key, value in stats.items():
            lo, hi = STATS[key]
            require(type(value) in (int, float) and lo <= value <= hi, "Invalid stat: " + key)
    for entry in data["characters"]:
        require(isinstance(entry.get("name"), str) and 0 < len(entry["name"]) <= 80, "Invalid hero name")
        require(assets.get(identifier(entry.get("mesh"))) == "skeletal_mesh", "Missing character mesh")
        animations = entry.get("animations")
        require(isinstance(animations, dict) and set(animations) <=
                {"idle", "walk", "run", "guard", "basic_1", "basic_2", "basic_3", "q", "e", "f", "r", "dodge", "death",
                 "jump", "hurt", "stun", "dodge_left", "dodge_right", "dodge_back"},
                "Invalid animation mapping")
        require(all(assets.get(identifier(v)) == "animation" for v in animations.values()), "Unknown animation ID")
        for key in ("right_hand", "left_hand"):
            if key in entry:
                require(assets.get(identifier(entry[key])) == "static_mesh", "Unknown equipment mesh: " + key)
    return data


def prepare(path, inbox=INBOX, dest=DEST):
    data = read_manifest(path, inbox)
    dest = Path(dest)
    dest.mkdir(parents=True, exist_ok=True)
    (dest / "import_plan.json").write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    with (dest / "item_catalog.csv").open("w", encoding="utf-8-sig", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=["id", "name", "kind", "tier", *STATS])
        writer.writeheader()
        for item in data["items"]:
            writer.writerow({**{k: item[k] for k in ("id", "name", "kind", "tier")}, **item["stats"]})
    return data


def import_in_editor(path):
    """Interactive import into isolated folders; no overwrites or automatic saves."""
    import unreal
    data = read_manifest(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    # Preflight every target before starting, and import skeletons before clips.
    for asset in data["assets"]:
        if unreal.EditorAssetLibrary.does_directory_exist(asset["destination"]):
            raise ValueError("Destination already exists: " + asset["destination"])
    order = {"texture": 0, "static_mesh": 1, "skeletal_mesh": 2, "animation": 3}
    for asset in sorted(data["assets"], key=lambda a: order[a["kind"]]):
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", asset["resolved_file"])
        task.set_editor_property("destination_path", asset["destination"])
        task.set_editor_property("automated", False)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", False)
        tools.import_asset_tasks([task])
        if not task.get_editor_property("imported_object_paths"):
            raise RuntimeError("Import cancelled or failed: " + asset["id"])
        unreal.log("Imported for review: " + asset["id"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    args = parser.parse_args()
    result = prepare(args.manifest)
    print("Plan prepared:", len(result["assets"]), "assets,", len(result["items"]), "items,",
          len(result["characters"]), "characters. No game assets modified.")
