package by.bsuir.gameshelf.library;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Path;
import java.time.Clock;
import java.time.Instant;
import java.time.ZoneOffset;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import by.bsuir.gameshelf.progress.GameStatus;
import by.bsuir.gameshelf.storage.Database;
import by.bsuir.gameshelf.storage.StatusChangeRepository;

/** REQ-FUNC-001 и REQ-FUNC-004 (сценарии tests/UC01, UC04). */
class GameServiceTest {

    @TempDir
    Path dir;
    private Database db;
    private GameService games;

    @BeforeEach
    void setUp() {
        db = Database.open(dir.resolve("gs.db"));
        games = new GameService(db, Clock.fixed(Instant.parse("2026-11-26T12:00:00Z"), ZoneOffset.UTC));
    }

    @AfterEach
    void tearDown() {
        db.close();
    }

    @Test
    void gameWithValidFieldsIsAddedAsBacklog() {
        GameService.AddResult r = games.add(GameForm.of("  Frostbound  ", 1).withEstimate(40), false);
        long id = r.addedId().orElseThrow();
        assertEquals("Frostbound", games.find(id).orElseThrow().title());
        assertEquals("BACKLOG", games.find(id).orElseThrow().status());
        var history = db.read(c -> new StatusChangeRepository().findByGame(c, id));
        assertEquals(1, history.size());
        assertEquals(null, history.get(0).from());
    }

    @Test
    void emptyOrLongTitleIsRejected() {
        ValidationException e = assertThrows(ValidationException.class, () -> games.add(GameForm.of("   ", 1), false));
        assertEquals("title", e.field());
        assertThrows(ValidationException.class, () -> games.add(GameForm.of("x".repeat(201), 1), false));
        assertTrue(games.add(GameForm.of("x".repeat(200), 1), false).addedId().isPresent());
    }

    @Test
    void otherFieldsAreChecked() {
        assertEquals("estimate", assertThrows(ValidationException.class,
                () -> games.add(GameForm.of("A", 1).withEstimate(0.4), false)).field());
        assertEquals("platform", assertThrows(ValidationException.class,
                () -> games.add(GameForm.of("A", 99), false)).field());
        assertEquals("rating", assertThrows(ValidationException.class, () -> games.add(
                new GameForm("A", 1, GameStatus.BACKLOG, null, false, 0, null, 11, null), false)).field());
        assertEquals("notes", assertThrows(ValidationException.class, () -> games.add(
                new GameForm("A", 1, GameStatus.BACKLOG, null, false, 0, null, null, "n".repeat(5001)), false))
                .field());
        assertEquals("preTracked", assertThrows(ValidationException.class, () -> games.add(
                new GameForm("A", 1, GameStatus.BACKLOG, null, false, -5, null, null, null), false)).field());
    }

    @Test
    void duplicateNeedsConfirmation() {
        long first = games.add(GameForm.of("Frostbound", 1), false).addedId().orElseThrow();
        GameService.AddResult dup = games.add(GameForm.of("FROSTBOUND", 1), false);
        assertTrue(dup.needsConfirmation());
        assertEquals(first, dup.duplicateOf().orElseThrow());
        assertFalse(games.add(GameForm.of("Frostbound", 2), false).needsConfirmation());   // другая платформа
        assertTrue(games.add(GameForm.of("Frostbound", 1), true).addedId().isPresent());
    }

    @Test
    void updateChangesFieldsButNotStatus() {
        long id = games.add(GameForm.of("Frostbound", 1).withStatus(GameStatus.PLAYING), false)
                .addedId().orElseThrow();
        games.update(id, GameForm.of("Frostbound: Remastered", 2).withEstimate(55).withStatus(GameStatus.DROPPED));
        var row = games.find(id).orElseThrow();
        assertEquals("Frostbound: Remastered", row.title());
        assertEquals(55.0, row.estimateHours());
        assertEquals("PLAYING", row.status());
        assertThrows(IllegalArgumentException.class, () -> games.update(999, GameForm.of("X", 1)));
        assertThrows(ValidationException.class, () -> games.update(id, GameForm.of("X", 99)));
    }

    @Test
    void deleteRemovesGame() {
        long id = games.add(GameForm.of("Frostbound", 1), false).addedId().orElseThrow();
        assertTrue(games.delete(id));
        assertTrue(games.find(id).isEmpty());
        assertFalse(games.delete(id));
    }
}
