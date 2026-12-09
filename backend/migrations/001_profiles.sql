-- Development-only SQLite schema. Apply to an empty database via init_db.py.
-- External identity fields must come from verified authentication, never a client-supplied guest ID.
BEGIN IMMEDIATE;
CREATE TABLE accounts (
    account_id TEXT PRIMARY KEY NOT NULL CHECK(length(account_id)=36),
    identity_issuer TEXT NOT NULL CHECK(length(identity_issuer) BETWEEN 1 AND 512),
    identity_subject TEXT NOT NULL CHECK(length(identity_subject) BETWEEN 1 AND 512),
    display_name TEXT NOT NULL CHECK(length(display_name) BETWEEN 3 AND 20),
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE(identity_issuer, identity_subject)
);
CREATE TABLE matches (
    match_id TEXT PRIMARY KEY NOT NULL CHECK(length(match_id)=36),
    server_id TEXT NOT NULL CHECK(length(server_id) BETWEEN 1 AND 128),
    game_version TEXT NOT NULL,
    finished_at TEXT NOT NULL,
    starting_competitors INTEGER NOT NULL CHECK(starting_competitors BETWEEN 2 AND 40),
    mode TEXT NOT NULL CHECK(mode IN ('casual','ranked')),
    status TEXT NOT NULL CHECK(status IN ('completed','aborted'))
);
CREATE TABLE match_results (
    match_id TEXT NOT NULL REFERENCES matches(match_id) ON DELETE RESTRICT,
    account_id TEXT NOT NULL REFERENCES accounts(account_id) ON DELETE RESTRICT,
    placement INTEGER NOT NULL CHECK(placement BETWEEN 1 AND 40),
    eliminations INTEGER NOT NULL CHECK(eliminations BETWEEN 0 AND 39),
    disconnected INTEGER NOT NULL DEFAULT 0 CHECK(disconnected IN (0,1)),
    CHECK(placement<>1 OR disconnected=0),
    PRIMARY KEY(match_id, account_id)
);
CREATE UNIQUE INDEX one_human_winner ON match_results(match_id) WHERE placement=1;
CREATE INDEX results_by_account ON match_results(account_id);
CREATE VIEW player_casual_stats AS
SELECT a.account_id, COUNT(r.match_id) AS matches,
       COALESCE(SUM(CASE WHEN r.placement=1 THEN 1 ELSE 0 END),0) AS wins,
       COALESCE(SUM(r.eliminations),0) AS eliminations,
       MIN(r.placement) AS best_placement
FROM accounts a
LEFT JOIN (match_results r INNER JOIN matches m
           ON m.match_id=r.match_id AND m.status='completed' AND m.mode='casual')
ON a.account_id=r.account_id
GROUP BY a.account_id;
PRAGMA user_version=1;
COMMIT;
