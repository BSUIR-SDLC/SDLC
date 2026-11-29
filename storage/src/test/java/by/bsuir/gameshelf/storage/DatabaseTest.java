package by.bsuir.gameshelf.storage;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Path;
import java.time.LocalDateTime;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

class DatabaseTest {

    @TempDir
    Path dir;

    private static GameRow game(String title, long platform) {
        return new GameRow(0, title, platform, "BACKLOG", 40.0, false, 0, null, null, null,
                LocalDateTime.of(2026, 11, 26, 12, 0));
    }

    @Test
    void migrationCreatesDefaultPlatforms() {
        try (Database db = Database.open(dir.resolve("gs.db"))) {
            var platforms = db.read(c -> new PlatformRepository().findAll(c));
            assertEquals(5, platforms.size());
            assertTrue(platforms.containsValue("Switch"));
        }
    }

    @Test
    void reopeningDoesNotRepeatMigration() {
        Path file = dir.resolve("gs.db");
        Database.open(file).close();
        try (Database db = Database.open(file)) {
            assertEquals(5, db.read(c -> new PlatformRepository().findAll(c)).size());
        }
    }

    @Test
    void failedTransactionLeavesNoRows() {
        try (Database db = Database.open(dir.resolve("gs.db"))) {
            GameRepository games = new GameRepository();
            assertThrows(IllegalStateException.class, () -> db.inTransaction(c -> {
                games.insert(c, game("Frostbound", 1));
                throw new IllegalStateException("обрыв посередине");
            }));
            assertEquals(0, db.read(games::findAll).size());
        }
    }

    @Test
    void deletingGameRemovesSessionsAndHistory() {
        try (Database db = Database.open(dir.resolve("gs.db"))) {
            GameRepository games = new GameRepository();
            PlaythroughRepository pts = new PlaythroughRepository();
            SessionRepository sessions = new SessionRepository();
            StatusChangeRepository history = new StatusChangeRepository();
            LocalDateTime t = LocalDateTime.of(2026, 11, 26, 19, 0);
            long id = db.inTransaction(c -> {
                long g = games.insert(c, game("Frostbound", 1));
                long p = pts.insert(c, g, 1, t);
                sessions.insert(c, new SessionRow(0, p, t, t.plusHours(2), "MANUAL", false));
                history.insert(c, new StatusChangeRepository.Row(g, p, null, "BACKLOG", t));
                return g;
            });
            assertEquals(1, db.read(c -> sessions.findByGame(c, id)).size());
            boolean deleted = db.inTransaction(c -> games.delete(c, id));
            assertTrue(deleted);
            assertEquals(0, db.read(c -> sessions.findByGame(c, id)).size());
            assertEquals(0, db.read(c -> history.findByGame(c, id)).size());
        }
    }
}
