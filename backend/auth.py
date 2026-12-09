"""Local development authentication. Not a public identity provider."""
import hashlib
import hmac
import re
import secrets
import sqlite3
import time
import uuid
from contextlib import closing
from pathlib import Path

SESSION_SECONDS = 12 * 60 * 60
MAX_SESSIONS = 5
NAME = re.compile(r"[A-Za-z0-9_-]{3,20}\Z")
TOKEN = re.compile(r"[A-Za-z0-9_-]{43}\Z")
DUMMY_SALT = bytes(16)


class AuthError(Exception):
    def __init__(self, status: int, message: str):
        super().__init__(message)
        self.status = status


def password_hash(password: str, salt: bytes) -> bytes:
    return hashlib.scrypt(password.encode("utf-8"), salt=salt, n=2**17,
                          r=8, p=1, dklen=32, maxmem=256 * 1024 * 1024)


def valid_name(value):
    return isinstance(value, str) and NAME.fullmatch(value) is not None


def valid_password(value):
    if not isinstance(value, str) or not 12 <= len(value) <= 128:
        return False
    try:
        return len(value.encode("utf-8")) <= 512
    except UnicodeError:
        return False


def digest_token(token):
    if not isinstance(token, str) or not TOKEN.fullmatch(token):
        raise AuthError(401, "invalid_session")
    return hashlib.sha256(token.encode("ascii")).digest()


class AuthStore:
    def __init__(self, path: Path):
        self.path = path

    def connect(self):
        db = sqlite3.connect(self.path, timeout=5)
        db.row_factory = sqlite3.Row
        db.execute("PRAGMA foreign_keys=ON")
        return db

    def register(self, username, password, display_name):
        if not valid_name(username) or not valid_name(display_name) or not valid_password(password):
            raise AuthError(400, "invalid_registration")
        username = username.lower()
        account_id = str(uuid.uuid4())
        salt = secrets.token_bytes(16)
        hashed = password_hash(password, salt)
        with closing(self.connect()) as db:
            try:
                with db:
                    db.execute("INSERT INTO accounts(account_id,identity_issuer,identity_subject,display_name) VALUES(?,?,?,?)",
                               (account_id, "shadow-dev-local", account_id, display_name))
                    db.execute("INSERT INTO local_credentials(account_id,username,password_salt,password_hash) VALUES(?,?,?,?)",
                               (account_id, username, salt, hashed))
            except sqlite3.IntegrityError:
                raise AuthError(409, "registration_unavailable") from None
        return {"account_id": account_id, "display_name": display_name}

    def login(self, username, password):
        if not valid_name(username) or not valid_password(password):
            raise AuthError(401, "invalid_credentials")
        with closing(self.connect()) as db:
            row = db.execute("SELECT account_id,password_salt,password_hash FROM local_credentials WHERE username=?",
                             (username.lower(),)).fetchone()
            candidate = password_hash(password, row["password_salt"] if row else DUMMY_SALT)
            expected = row["password_hash"] if row else bytes(32)
            if not hmac.compare_digest(candidate, expected) or row is None:
                raise AuthError(401, "invalid_credentials")
            token = secrets.token_urlsafe(32)
            now = int(time.time())
            expires = now + SESSION_SECONDS
            account_id = row["account_id"]
            with db:
                db.execute("DELETE FROM auth_sessions WHERE expires_at<=?", (now,))
                db.execute("INSERT INTO auth_sessions VALUES(?,?,?,?)",
                           (digest_token(token), account_id, now, expires))
                db.execute("""DELETE FROM auth_sessions WHERE account_id=? AND token_hash NOT IN
                    (SELECT token_hash FROM auth_sessions WHERE account_id=?
                     ORDER BY created_at DESC, rowid DESC LIMIT ?)""",
                           (account_id, account_id, MAX_SESSIONS))
            return {"access_token": token, "token_type": "Bearer", "expires_at": expires}

    def profile(self, token):
        hashed = digest_token(token)
        with closing(self.connect()) as db:
            row = db.execute("""SELECT a.account_id,a.display_name,s.matches,s.wins,s.eliminations,s.best_placement
                FROM auth_sessions t JOIN accounts a ON a.account_id=t.account_id
                JOIN player_casual_stats s ON s.account_id=a.account_id
                WHERE t.token_hash=? AND t.expires_at>?""", (hashed, int(time.time()))).fetchone()
            if row is None:
                raise AuthError(401, "invalid_session")
            return dict(row)

    def logout(self, token):
        hashed = digest_token(token)
        with closing(self.connect()) as db:
            with db:
                db.execute("DELETE FROM auth_sessions WHERE token_hash=?", (hashed,))
