"""Initialize or migrate a development SQLite database to schema v2."""
import argparse
import sqlite3
from contextlib import closing
from pathlib import Path

ROOT = Path(__file__).resolve().parent

def initialize(path: Path) -> None:
    path = path.resolve()
    path.parent.mkdir(parents=True, exist_ok=True)
    with closing(sqlite3.connect(path)) as db:
        db.execute("PRAGMA foreign_keys=ON")
        version = db.execute("PRAGMA user_version").fetchone()[0]
        if version not in (0, 1, 2):
            raise RuntimeError("Unsupported schema version")
        if version == 0:
            if db.execute("SELECT name FROM sqlite_master WHERE name NOT LIKE 'sqlite_%'").fetchone():
                raise RuntimeError("Refusing to overwrite an existing database")
            db.executescript((ROOT / "migrations" / "001_profiles.sql").read_text(encoding="utf-8"))
            version = 1
        required = {"accounts", "matches", "match_results", "player_casual_stats"}
        actual = {row[0] for row in db.execute(
            "SELECT name FROM sqlite_master WHERE type IN ('table','view')"
        )}
        if not required <= actual:
            raise RuntimeError("Existing database schema is incomplete")
        if version == 1:
            db.executescript((ROOT / "migrations" / "002_auth.sql").read_text(encoding="utf-8"))
        actual = {row[0] for row in db.execute(
            "SELECT name FROM sqlite_master WHERE type='table'"
        )}
        if not {"local_credentials", "auth_sessions"} <= actual:
            raise RuntimeError("Authentication schema is incomplete")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--db", type=Path, default=ROOT / "data" / "shadow_dev.sqlite3")
    args = parser.parse_args()
    initialize(args.db)
    print(f"Development schema v2 ready: {args.db.resolve()}")
