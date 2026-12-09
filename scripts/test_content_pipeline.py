import json
import tempfile
import unittest
from pathlib import Path
from content_pipeline import read_manifest, prepare


class ContentPipelineTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.inbox = self.root / "inbox"
        self.inbox.mkdir()
        (self.inbox / "hero.fbx").write_bytes(b"synthetic placeholder; never import")
        self.data = {"schema": 1, "assets": [], "items": [], "characters": []}
        self.path = self.root / "manifest.json"
        self.rights = dict(creator="Test", license="Test fixture", source="Generated",
                           approved_for_project=True)

    def manifest(self):
        self.path.write_text(json.dumps(self.data), encoding="utf-8")
        return self.path

    def test_valid_plan(self):
        self.data["assets"].append(dict(self.rights, id="hero_mesh", kind="skeletal_mesh", file="hero.fbx"))
        result = prepare(self.manifest(), self.inbox, self.root / "out")
        self.assertEqual(result["assets"][0]["destination"], "/Game/ShadowReborn/Imported/hero_mesh")
        self.assertTrue((self.root / "out" / "item_catalog.csv").is_file())

    def test_reject_missing_approval(self):
        self.data["assets"].append(dict(self.rights, id="hero_mesh", kind="skeletal_mesh", file="hero.fbx",
                                        approved_for_project=False))
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)

    def test_reject_escape(self):
        self.data["assets"].append(dict(self.rights, id="hero_mesh", kind="skeletal_mesh", file="../hero.fbx"))
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)

    def test_reject_invalid_stats(self):
        self.data["items"].append(dict(self.rights, id="bad_item", kind="weapon", tier=5, name="Test",
                                       stats={"critical_percent": 120}))
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)

    def test_knight_manifest_guard_and_equipment(self):
        for filename in ("guard.fbx", "sword.fbx", "shield.fbx"):
            (self.inbox / filename).write_bytes(b"synthetic fixture")
        self.data["assets"].extend([
            dict(self.rights, id="hero_mesh", kind="skeletal_mesh", file="hero.fbx"),
            dict(self.rights, id="guard_clip", kind="animation", file="guard.fbx"),
            dict(self.rights, id="sword", kind="static_mesh", file="sword.fbx"),
            dict(self.rights, id="shield", kind="static_mesh", file="shield.fbx"),
        ])
        self.data["characters"].append(dict(self.rights, id="knight", name="Knight",
            mesh="hero_mesh", animations={"guard": "guard_clip"},
            right_hand="sword", left_hand="shield"))
        result=read_manifest(self.manifest(), self.inbox)
        self.assertEqual(result["characters"][0]["animations"]["guard"], "guard_clip")
        self.data["characters"][0]["right_hand"]="guard_clip"
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)

    def test_reject_boolean_schema(self):
        self.data["schema"]=True
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)

    def test_reject_unhashable_kind(self):
        self.data["assets"].append(dict(self.rights, id="hero_mesh", kind=[], file="hero.fbx"))
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)

    def test_reject_csv_formula_with_spaces(self):
        self.data["items"].append(dict(self.rights,id="unsafe",kind="weapon",tier=1,
                                       name="  =1+1",stats={}))
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)

    def test_reject_malformed_mesh_reference(self):
        self.data["characters"].append(dict(self.rights,id="hero",name="Hero",mesh=[],animations={}))
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)

    def test_optional_clips(self):
        (self.inbox / "hurt.fbx").write_bytes(b"fixture")
        self.data["assets"].extend([
            dict(self.rights,id="hero_mesh",kind="skeletal_mesh",file="hero.fbx"),
            dict(self.rights,id="hurt_clip",kind="animation",file="hurt.fbx"),
        ])
        self.data["characters"].append(dict(self.rights,id="hero",name="Hero",mesh="hero_mesh",
                                            animations={"hurt":"hurt_clip"}))
        self.assertEqual(read_manifest(self.manifest(),self.inbox)["characters"][0]["animations"]["hurt"],"hurt_clip")

    def test_reject_missing_mesh(self):
        self.data["characters"].append(dict(self.rights, id="hero", name="Test", mesh="absent", animations={}))
        with self.assertRaises(ValueError):
            read_manifest(self.manifest(), self.inbox)


if __name__ == "__main__":
    unittest.main()
