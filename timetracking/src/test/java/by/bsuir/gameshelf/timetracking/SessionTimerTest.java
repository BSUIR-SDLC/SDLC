package by.bsuir.gameshelf.timetracking;

import static by.bsuir.gameshelf.timetracking.SessionService.ReplayChoice.KEEP_STATUS;
import static by.bsuir.gameshelf.timetracking.SessionService.ReplayChoice.NOT_ASKED;
import static by.bsuir.gameshelf.timetracking.SessionService.ReplayChoice.START_REPLAY;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Path;
import java.time.Duration;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import by.bsuir.gameshelf.progress.GameStatus;
import by.bsuir.gameshelf.timetracking.SessionService.StartResult;

/** REQ-FUNC-006: критерии приёмки таймера сессии. */
class SessionTimerTest {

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
    void sessionFrom1900To2130IsSavedAsTwoAndHalfHours() {
        long g = f.game("Frostbound", "PLAYING");
        assertEquals(StartResult.STARTED, f.service.start(g, false, NOT_ASKED));
        f.clock.advance(Duration.ofMinutes(150));
        SessionService.StopResult r = f.service.stop();
        assertTrue(r.saved());
        assertEquals(Duration.ofMinutes(150), f.service.totalPlayed(g));
        assertEquals(SessionSource.TIMER, f.service.sessionsOf(g).get(0).source());
    }

    @Test
    void sessionShorterThanMinuteIsNotSaved() {
        long g = f.game("Frostbound", "PLAYING");
        f.service.start(g, false, NOT_ASKED);
        f.clock.advance(Duration.ofSeconds(45));
        assertFalse(f.service.stop().saved());
        assertEquals(0, f.service.sessionsOf(g).size());
    }

    @Test
    void secondSessionNeedsConfirmationAndStopsFirst() {
        long a = f.game("Frostbound", "PLAYING");
        long b = f.game("Lantern Keeper", "PLAYING");
        f.service.start(a, false, NOT_ASKED);
        f.clock.advance(Duration.ofMinutes(30));
        assertEquals(StartResult.NEEDS_CONFIRMATION, f.service.start(b, false, NOT_ASKED));
        assertEquals(a, f.service.active().orElseThrow().gameId());
        assertEquals(StartResult.STARTED, f.service.start(b, true, NOT_ASKED));
        assertEquals(Duration.ofMinutes(30), f.service.totalPlayed(a));
        assertEquals(b, f.service.active().orElseThrow().gameId());
        assertEquals(StartResult.ALREADY_RUNNING, f.service.start(b, false, NOT_ASKED));
    }

    @Test
    void startFromBacklogSwitchesStatusToPlaying() {
        long g = f.game("Frostbound", "BACKLOG");
        f.service.start(g, false, NOT_ASKED);
        assertEquals(GameStatus.PLAYING, f.statuses.statusOf(g));
        assertEquals(Duration.ZERO, f.service.timer().elapsed());
    }

    @Test
    void completedGameAsksAboutReplay() {
        long g = f.game("Frostbound", "COMPLETED");
        assertEquals(StartResult.ASK_REPLAY, f.service.start(g, false, NOT_ASKED));
        assertTrue(f.service.active().isEmpty());
        assertEquals(StartResult.STARTED, f.service.start(g, false, KEEP_STATUS));
        assertEquals(GameStatus.COMPLETED, f.statuses.statusOf(g));
    }

    @Test
    void replayChoiceStartsNewPlaythrough() {
        long g = f.game("Frostbound", "COMPLETED_100");
        assertEquals(StartResult.STARTED, f.service.start(g, false, START_REPLAY));
        assertEquals(GameStatus.PLAYING, f.statuses.statusOf(g));
    }

    @Test
    void stopWithoutActiveSessionFails() {
        assertThrows(IllegalStateException.class, () -> f.service.stop());
        SessionTimer t = new SessionTimer(f.clock);
        t.start(1);
        assertThrows(IllegalStateException.class, () -> t.start(2));
    }
}
