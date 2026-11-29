-- GameShelf: исходная схема (SDD, представление 005-information; ADR-0002)
CREATE TABLE platform (
    id   INTEGER PRIMARY KEY,
    name TEXT    NOT NULL UNIQUE COLLATE NOCASE
);

INSERT INTO platform (name) VALUES ('PC'), ('PS5'), ('PS4'), ('Xbox Series'), ('Switch');

CREATE TABLE game (
    id                  INTEGER PRIMARY KEY,
    title               TEXT    NOT NULL CHECK (length(title) BETWEEN 1 AND 200),
    platform_id         INTEGER NOT NULL REFERENCES platform (id),
    status              TEXT    NOT NULL DEFAULT 'BACKLOG',
    estimate_hours      REAL    CHECK (estimate_hours IS NULL OR estimate_hours BETWEEN 0.5 AND 1000),
    endless             INTEGER NOT NULL DEFAULT 0,
    pre_tracked_minutes INTEGER NOT NULL DEFAULT 0 CHECK (pre_tracked_minutes >= 0),
    exe_path            TEXT,
    steam_app_id        INTEGER,
    rawg_id             INTEGER,
    user_rating         INTEGER CHECK (user_rating IS NULL OR user_rating BETWEEN 1 AND 10),
    notes               TEXT    CHECK (notes IS NULL OR length(notes) <= 5000),
    created_at          TEXT    NOT NULL
);

CREATE INDEX game_title_platform ON game (title COLLATE NOCASE, platform_id);

CREATE TABLE playthrough (
    id          INTEGER PRIMARY KEY,
    game_id     INTEGER NOT NULL REFERENCES game (id) ON DELETE CASCADE,
    number      INTEGER NOT NULL,
    started_at  TEXT    NOT NULL,
    finished_at TEXT,
    UNIQUE (game_id, number)
);

CREATE TABLE play_session (
    id             INTEGER PRIMARY KEY,
    playthrough_id INTEGER NOT NULL REFERENCES playthrough (id) ON DELETE CASCADE,
    start_at       TEXT    NOT NULL,
    end_at         TEXT    NOT NULL,
    source         TEXT    NOT NULL,
    open           INTEGER NOT NULL DEFAULT 0
);

CREATE INDEX play_session_playthrough ON play_session (playthrough_id, start_at);

CREATE TABLE status_change (
    id             INTEGER PRIMARY KEY,
    game_id        INTEGER NOT NULL REFERENCES game (id) ON DELETE CASCADE,
    playthrough_id INTEGER REFERENCES playthrough (id) ON DELETE CASCADE,
    from_status    TEXT,
    to_status      TEXT    NOT NULL,
    changed_at     TEXT    NOT NULL
);

CREATE TABLE setting (
    key   TEXT PRIMARY KEY,
    value TEXT NOT NULL
);
