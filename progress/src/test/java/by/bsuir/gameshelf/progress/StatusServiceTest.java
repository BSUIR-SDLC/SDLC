package by.bsuir.gameshelf.progress;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import java.nio.file.Path;
import java.time.Clock;
import java.time.Instant;
import java.time.LocalDateTime;
import java.time.ZoneId;
import java.util.Optional;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import by.bsuir.gameshelf.storage.Database;
import by.bsuir.gameshelf.storage.GameRepository;
import by.bsuir.gameshelf.storage.GameRow;
import by.bsuir.gameshelf.storage.PlaythroughRepository;
import by.bsuir.gameshelf.storage.StatusChangeRepository;

class StatusServiceTest {

    @TempDir
    Path dir;
    private Database db;
    private StatusService service;
    private long gameId;

    @BeforeEach
    void setUp() {
        db = Database.open(dir.resolve("gs.db"));
        Clock clock = Clock.fixed(Instant.parse("2026-11-26T17:00:00Z"), ZoneId.of("Europe/Minsk"));
        service = new StatusService(db, clock);
        LocalDateTime t = LocalDateTime.now(clock);
        gameId = db.inTransaction(c -> {
            long id = new GameRepository().insert(c,
                    new GameRow(0, "Frostbound", 1, "BACKLOG", 40.0, false, 0, null, null, null, t));
            new PlaythroughRepository().insert(c, id, 1, t);
            return id;
        });
    }

    @AfterEach
    void tearDown() {
        db.close();
    }

    @Test
    void manualChangeIsSavedWithHistory() {
        service.change(gameId, GameStatus.ON_HOLD);
        assertEquals(GameStatus.ON_HOLD, service.statusOf(gameId));
        var rows = db.read(c -> new StatusChangeRepository().findByGame(c, gameId));
        assertEquals(1, rows.size());
        assertEquals("BACKLOG", rows.get(0).from());
        assertEquals("ON_HOLD", rows.get(0).to());
    }

    @Test
    void forbiddenChangeKeepsStatusAndHistory() {
        assertThrows(IllegalTransitionException.class, () -> service.change(gameId, GameStatus.COMPLETED_100));
        assertEquals(GameStatus.BACKLOG, service.statusOf(gameId));
        assertEquals(0, db.read(c -> new StatusChangeRepository().findByGame(c, gameId)).size());
    }

    @Test
    void sessionStartAutoChangesStatusOnce() {
        assertEquals(Optional.of(GameStatus.PLAYING), db.inTransaction(c -> service.onSessionStart(c, gameId)));
        assertEquals(Optional.empty(), db.inTransaction(c -> service.onSessionStart(c, gameId)));
        assertEquals(GameStatus.PLAYING, service.statusOf(gameId));
    }

    @Test
    void replayStartsSecondPlaythrough() {
        service.change(gameId, GameStatus.PLAYING);
        service.change(gameId, GameStatus.COMPLETED);
        assertEquals(2, service.startReplay(gameId));
        assertEquals(GameStatus.PLAYING, service.statusOf(gameId));
        assertThrows(IllegalTransitionException.class, () -> service.startReplay(gameId));
    }

    @Test
    void unknownGameIsRejected() {
        assertThrows(IllegalArgumentException.class, () -> service.statusOf(999));
        assertEquals(StatusPolicy.class, service.policy().getClass());
    }
}
