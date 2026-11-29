package by.bsuir.gameshelf.progress;

import static by.bsuir.gameshelf.progress.GameStatus.BACKLOG;
import static by.bsuir.gameshelf.progress.GameStatus.COMPLETED;
import static by.bsuir.gameshelf.progress.GameStatus.COMPLETED_100;
import static by.bsuir.gameshelf.progress.GameStatus.DROPPED;
import static by.bsuir.gameshelf.progress.GameStatus.ON_HOLD;
import static by.bsuir.gameshelf.progress.GameStatus.PLAYING;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.Optional;
import java.util.Set;
import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

/** REQ-FUNC-005: все 36 пар «из → в» таблицы 5.2 SRS. */
class StatusTransitionTest {

    private final StatusPolicy policy = new StatusPolicy();

    /** Пары, разрешённые пользователю («+» и «+ / а»). */
    private static final Set<String> MANUAL = Set.of(
            "BACKLOG>PLAYING", "BACKLOG>ON_HOLD", "BACKLOG>COMPLETED", "BACKLOG>DROPPED",
            "PLAYING>BACKLOG", "PLAYING>ON_HOLD", "PLAYING>COMPLETED", "PLAYING>COMPLETED_100", "PLAYING>DROPPED",
            "ON_HOLD>BACKLOG", "ON_HOLD>PLAYING", "ON_HOLD>COMPLETED", "ON_HOLD>DROPPED",
            "COMPLETED>COMPLETED_100",
            "DROPPED>BACKLOG", "DROPPED>PLAYING");

    static Stream<Arguments> allPairs() {
        return Stream.of(GameStatus.values())
                .flatMap(from -> Stream.of(GameStatus.values()).map(to -> Arguments.of(from, to)));
    }

    @ParameterizedTest(name = "{0} → {1}")
    @MethodSource("allPairs")
    void userTransitionMatchesTable(GameStatus from, GameStatus to) {
        boolean expected = MANUAL.contains(from + ">" + to);
        assertEquals(expected, policy.allows(from, to, Trigger.USER));
        if (expected) {
            assertEquals(to, policy.change(from, to, Trigger.USER));
        } else {
            IllegalTransitionException e = assertThrows(IllegalTransitionException.class,
                    () -> policy.change(from, to, Trigger.USER));
            assertEquals(from, e.from());
            assertEquals(to, e.to());
            assertTrue(e.getMessage().contains("не допускается"));
        }
    }

    @Test
    void tableHasThirtySixCells() {
        assertEquals(36, allPairs().count());
    }

    @Test
    void sessionStartMovesToPlayingOnlyFromThreeStatuses() {
        assertEquals(Optional.of(PLAYING), policy.onSessionStart(BACKLOG));
        assertEquals(Optional.of(PLAYING), policy.onSessionStart(ON_HOLD));
        assertEquals(Optional.of(PLAYING), policy.onSessionStart(DROPPED));
        assertEquals(Optional.empty(), policy.onSessionStart(PLAYING));
        assertEquals(Optional.empty(), policy.onSessionStart(COMPLETED));
        assertEquals(Optional.empty(), policy.onSessionStart(COMPLETED_100));
    }

    @Test
    void completedGamesReturnToPlayingOnlyByReplay() {
        assertFalse(policy.allows(COMPLETED, PLAYING, Trigger.USER));
        assertTrue(policy.allows(COMPLETED, PLAYING, Trigger.REPLAY));
        assertTrue(policy.allows(COMPLETED_100, PLAYING, Trigger.REPLAY));
        assertFalse(policy.allows(BACKLOG, PLAYING, Trigger.REPLAY));
        assertTrue(policy.asksAboutReplay(COMPLETED));
        assertFalse(policy.asksAboutReplay(PLAYING));
    }

    @Test
    void statusTitlesAndGroups() {
        assertEquals("Пройдено на 100 %", COMPLETED_100.title());
        assertTrue(ON_HOLD.inBacklog());
        assertFalse(DROPPED.inBacklog());
    }
}
