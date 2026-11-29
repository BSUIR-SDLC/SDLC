package by.bsuir.gameshelf.timetracking;

import static by.bsuir.gameshelf.timetracking.SessionService.ReplayChoice.NOT_ASKED;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Path;
import java.time.Duration;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

/** REQ-REL-001: после аварийного завершения теряется не более 60 с сессии. */
class CrashRecoveryTest {

    @TempDir
    Path dir;
    private Fixture f;

    @BeforeEach
    void setUp() {
        f = new Fixture(dir);
    }

    @AfterEach
    void tearDown() {
        f.close();
    }

    @Test
    void tenMinutesOfPlayKeepAtLeastNineAfterCrash() {
        long g = f.game("Frostbound", "PLAYING");
        f.service.start(g, false, NOT_ASKED);
        for (int i = 0; i < 10; i++) {          // checkpoint раз в 60 с
            f.clock.advance(Duration.ofSeconds(59));
            f.service.checkpoint();
        }
        f.clock.advance(Duration.ofSeconds(50)); // процесс убит до следующей отметки
        SessionService afterRestart = f.restart();
        assertTrue(afterRestart.sessionsOf(g).isEmpty());   // открытая сессия в истории не видна
        assertEquals(1, afterRestart.recoverAfterCrash());
        Duration saved = afterRestart.totalPlayed(g);
        assertTrue(saved.compareTo(Duration.ofMinutes(9)) >= 0, saved.toString());
    }

    @Test
    void shortOpenSessionIsDroppedOnRecovery() {
        long g = f.game("Frostbound", "PLAYING");
        f.service.start(g, false, NOT_ASKED);
        f.clock.advance(Duration.ofSeconds(30));
        f.service.checkpoint();
        assertEquals(0, f.restart().recoverAfterCrash());
        assertTrue(f.service.sessionsOf(g).isEmpty());
    }

    @Test
    void activeSessionCannotBeEdited() {
        long g = f.game("Frostbound", "PLAYING");
        f.service.start(g, false, NOT_ASKED);
        long openId = f.db.read(c -> new by.bsuir.gameshelf.storage.SessionRepository().findOpen(c)).get(0).id();
        assertThrows(IllegalStateException.class,
                () -> f.service.edit(openId, f.clock.instant().atZone(f.clock.getZone()).toLocalDateTime(),
                        f.clock.instant().atZone(f.clock.getZone()).toLocalDateTime().plusHours(1)));
    }
}
