"""Initialize a development SQLite database; does not start a network service."""
import argparse
import sqlite3
from pathlib import Path

ROOT = Path(__file__).resolve().parent

def initialize(path: Path) -> None:
    path = path.resolve()
    path.parent.mkdir(parents=True, exist_ok=True)
    with sqlite3.connect(path) as db:
        db.execute("PRAGMA foreign_keys=ON")
        version = db.execute("PRAGMA user_version").fetchone()[0]
        if version == 1:
            required = {"accounts", "matches", "match_results", "player_casual_stats"}
            actual = {row[0] for row in db.execute(
                "SELECT name FROM sqlite_master WHERE type IN ('table','view')"
            )}
            if not required <= actual:
                raise RuntimeError("Existing database schema is incomplete")
            return
        if version != 0:
            raise RuntimeError("Unsupported schema version")
        if db.execute("SELECT name FROM sqlite_master WHERE name NOT LIKE 'sqlite_%'").fetchone():
            raise RuntimeError("Refusing to overwrite an existing database")
        db.executescript((ROOT / "migrations" / "001_profiles.sql").read_text(encoding="utf-8"))

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--db", type=Path, default=ROOT / "data" / "shadow_dev.sqlite3")
    args = parser.parse_args()
    initialize(args.db)
    print(f"Development schema v1 ready: {args.db.resolve()}")
