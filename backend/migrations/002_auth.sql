-- Development credentials only. Never store plaintext passwords or session tokens.
BEGIN IMMEDIATE;
CREATE TABLE local_credentials (
    account_id TEXT PRIMARY KEY NOT NULL REFERENCES accounts(account_id) ON DELETE RESTRICT,
    username TEXT NOT NULL UNIQUE COLLATE NOCASE CHECK(length(username) BETWEEN 3 AND 20),
    password_salt BLOB NOT NULL CHECK(length(password_salt)=16),
    password_hash BLOB NOT NULL CHECK(length(password_hash)=32),
    hash_version INTEGER NOT NULL DEFAULT 1 CHECK(hash_version=1)
);
CREATE TABLE auth_sessions (
    token_hash BLOB PRIMARY KEY NOT NULL CHECK(length(token_hash)=32),
    account_id TEXT NOT NULL REFERENCES accounts(account_id) ON DELETE CASCADE,
    created_at INTEGER NOT NULL,
    expires_at INTEGER NOT NULL CHECK(expires_at>created_at)
);
CREATE INDEX sessions_by_account ON auth_sessions(account_id, created_at);
CREATE INDEX sessions_by_expiration ON auth_sessions(expires_at);
PRAGMA user_version=2;
COMMIT;
