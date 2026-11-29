package by.bsuir.gameshelf.timetracking;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Path;
import java.time.Duration;
import java.time.LocalDate;
import java.time.LocalDateTime;
import java.util.Map;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

/** REQ-FUNC-008 и деление по суткам из REQ-FUNC-009. */
class ManualSessionTest {

    private static final LocalDateTime T2330 = LocalDateTime.of(2026, 11, 20, 23, 30);
    private static final LocalDateTime T0115 = LocalDateTime.of(2026, 11, 21, 1, 15);

    @TempDir
    Path dir;
    private Fixture f;
    private long game;

    @BeforeEach
    void setUp() {
        f = new Fixture(dir);
        game = f.game("Frostbound", "PLAYING");
    }

    @AfterEach
    void tearDown() {
        f.close();
    }

    @Test
    void sessionOverMidnightLastsOneHourFortyFive() {
        PlaySession s = f.service.addManual(game, T2330, T0115);
        assertEquals(Duration.ofMinutes(105), s.duration());
        assertEquals(SessionSource.MANUAL, s.source());
    }

    @Test
    void overMidnightSplitsIntoTwoDays() {
        Map<LocalDate, Duration> parts = SessionRules.splitByDay(T2330, T0115);
        assertEquals(Duration.ofMinutes(30), parts.get(LocalDate.of(2026, 11, 20)));
        assertEquals(Duration.ofMinutes(75), parts.get(LocalDate.of(2026, 11, 21)));
    }

    @Test
    void overlappingSessionIsRejected() {
        f.service.addManual(game, T2330, T0115);
        SessionOverlapException e = assertThrows(SessionOverlapException.class,
                () -> f.service.addManual(game, T2330.plusMinutes(60), Duration.ofHours(1)));
        assertEquals(T2330, e.conflicting().start());
        assertEquals(1, f.service.sessionsOf(game).size());
    }

    @Test
    void touchingSessionsDoNotOverlap() {
        f.service.addManual(game, T2330, T0115);
        f.service.addManual(game, T0115, Duration.ofMinutes(30));
        assertEquals(Duration.ofMinutes(135), f.service.totalPlayed(game));
    }

    @Test
    void sessionsOfOtherGameDoNotConflict() {
        long other = f.game("Lantern Keeper", "PLAYING");
        f.service.addManual(game, T2330, T0115);
        f.service.addManual(other, T2330, T0115);
        assertEquals(1, f.service.sessionsOf(other).size());
    }

    @Test
    void editAndDelete() {
        PlaySession a = f.service.addManual(game, T2330, T0115);
        PlaySession b = f.service.addManual(game, T0115.plusHours(1), Duration.ofHours(1));
        assertThrows(SessionOverlapException.class, () -> f.service.edit(b.id(), T0115.minusMinutes(30), T0115.plusHours(1)));
        PlaySession edited = f.service.edit(a.id(), T2330, T0115.minusMinutes(15));
        assertEquals(Duration.ofMinutes(90), edited.duration());
        assertTrue(f.service.delete(b.id()));
        assertFalse(f.service.delete(b.id()));
        assertEquals(1, f.service.sessionsOf(game).size());
        assertThrows(IllegalArgumentException.class, () -> f.service.edit(999, T2330, T0115));
    }

    @Test
    void endBeforeStartIsRejected() {
        assertThrows(IllegalArgumentException.class, () -> f.service.addManual(game, T0115, T2330));
    }
}
