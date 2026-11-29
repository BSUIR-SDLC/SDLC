package by.bsuir.gameshelf.progress;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import org.junit.jupiter.api.Test;

/** Контрольные примеры критерия приёмки REQ-FUNC-009. */
class PlaytimeCalculatorTest {

    @Test
    void remainingAndPercentForGameInProgress() {
        Progress p = PlaytimeCalculator.progress(40.0, false, 12.5, GameStatus.PLAYING);
        assertEquals(27.5, p.remainingHours().getAsDouble(), 1e-9);
        assertEquals(31, p.percent().getAsInt());
    }

    @Test
    void overrunGivesZeroRemainingAndHundredPercent() {
        Progress p = PlaytimeCalculator.progress(20.0, false, 26, GameStatus.PLAYING);
        assertEquals(0, p.remainingHours().getAsDouble(), 1e-9);
        assertEquals(100, p.percent().getAsInt());
    }

    @Test
    void completedGameIsAlwaysHundredPercent() {
        Progress p = PlaytimeCalculator.progress(40.0, false, 10, GameStatus.COMPLETED);
        assertEquals(100, p.percent().getAsInt());
        assertEquals(0, p.remainingHours().getAsDouble(), 1e-9);
    }

    @Test
    void noEstimateOrEndlessGivesNothing() {
        assertTrue(PlaytimeCalculator.progress(null, false, 5, GameStatus.PLAYING).percent().isEmpty());
        assertTrue(PlaytimeCalculator.progress(30.0, true, 5, GameStatus.PLAYING).remainingHours().isEmpty());
    }

    @Test
    void invalidArgumentsAreRejected() {
        assertThrows(IllegalArgumentException.class,
                () -> PlaytimeCalculator.progress(10.0, false, -1, GameStatus.PLAYING));
        assertThrows(IllegalArgumentException.class,
                () -> PlaytimeCalculator.progress(0.0, false, 1, GameStatus.PLAYING));
    }

    @Test
    void minutesToHours() {
        assertEquals(2.5, PlaytimeCalculator.hours(150), 1e-9);
    }
}
