"""Run: python -m unittest discover -s backend -p 'test_*.py' -v"""
import json
import sqlite3
import tempfile
import threading
import unittest
import urllib.error
import urllib.request
from pathlib import Path
from contextlib import closing

from auth import AuthStore, AuthError, digest_token
from init_db import initialize, ROOT
from server import LocalServer

PASSWORD = "Test-only-passphrase-42"


class AuthTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / "test.sqlite3"
        initialize(self.path)
        self.store = AuthStore(self.path)

    def test_migration_preserves_account(self):
        path = Path(self.temp.name) / "legacy.sqlite3"
        with closing(sqlite3.connect(path)) as db:
            db.executescript((ROOT / "migrations/001_profiles.sql").read_text())
            with db:
                db.execute("INSERT INTO accounts(account_id,identity_issuer,identity_subject,display_name) VALUES(?,?,?,?)",
                           ("12345678-1234-1234-1234-123456789012", "test", "subject", "Legacy"))
        initialize(path)
        initialize(path)
        with closing(sqlite3.connect(path)) as db:
            self.assertEqual(db.execute("PRAGMA user_version").fetchone()[0], 2)
            self.assertEqual(db.execute("SELECT display_name FROM accounts").fetchone()[0], "Legacy")

    def test_registration_login_logout(self):
        account = self.store.register("Test_User", PASSWORD, "Knight")
        with self.assertRaises(AuthError):
            self.store.register("test_user", PASSWORD, "Another")
        with self.assertRaises(AuthError):
            self.store.login("test_user", "Incorrect-password-42")
        token = self.store.login("TEST_USER", PASSWORD)["access_token"]
        profile = self.store.profile(token)
        self.assertEqual(profile["account_id"], account["account_id"])
        self.assertEqual(profile["matches"], 0)
        with closing(sqlite3.connect(self.path)) as db:
            salt, hashed = db.execute("SELECT password_salt,password_hash FROM local_credentials").fetchone()
            self.assertEqual(len(salt), 16)
            self.assertEqual(len(hashed), 32)
            self.assertNotEqual(hashed, PASSWORD.encode())
            self.assertEqual(db.execute("SELECT token_hash FROM auth_sessions").fetchone()[0], digest_token(token))
        self.store.logout(token)
        with self.assertRaises(AuthError):
            self.store.profile(token)

    def test_expiration(self):
        self.store.register("player", PASSWORD, "Player")
        token = self.store.login("player", PASSWORD)["access_token"]
        with closing(sqlite3.connect(self.path)) as db:
            with db:
                db.execute("UPDATE auth_sessions SET created_at=1,expires_at=2")
        with self.assertRaises(AuthError):
            self.store.profile(token)

    def test_bad_registration(self):
        for username, password in [("x", PASSWORD), ("player", "short"), ("a?b", PASSWORD)]:
            with self.assertRaises(AuthError):
                self.store.register(username, password, "Player")

    def test_http_flow(self):
        server = LocalServer(0, self.store)
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        self.addCleanup(server.server_close)
        self.addCleanup(worker.join, 5)
        self.addCleanup(server.shutdown)
        base = f"http://127.0.0.1:{server.server_port}"

        def request(path, body=None, token=None, headers=None):
            request_headers = dict(headers or {})
            if token:
                request_headers["Authorization"] = "Bearer " + token
            if body is not None:
                request_headers["Content-Type"] = "application/json"
            req = urllib.request.Request(base + path,
                data=None if body is None else json.dumps(body).encode(), headers=request_headers)
            try:
                response = urllib.request.urlopen(req, timeout=10)
            except urllib.error.HTTPError as err:
                response = err
            with response:
                return response.status, json.loads(response.read())

        self.assertEqual(request("/health")[0], 200)
        self.assertEqual(request("/v1/me")[0], 401)
        self.assertEqual(request("/health", headers={"Origin": "https://example.invalid"})[0], 403)
        self.assertEqual(request("/health", headers={"Host": "example.invalid"})[0], 403)
        self.assertEqual(request("/v1/login", {"username": "test", "password": PASSWORD, "extra": True})[0], 400)
        self.assertEqual(request("/v1/register", {"username": "test", "password": PASSWORD, "display_name": "Mage"})[0], 201)
        status, result = request("/v1/login", {"username": "test", "password": PASSWORD})
        self.assertEqual(status, 200)
        token = result["access_token"]
        self.assertEqual(request("/v1/me", token=token)[1]["display_name"], "Mage")
        self.assertEqual(request("/v1/logout", {}, token)[0], 200)
        self.assertEqual(request("/v1/me", token=token)[0], 401)
        self.assertEqual(request("/v1/match_results", {"wins": 999}, token)[0], 404)


if __name__ == "__main__":
    unittest.main()
