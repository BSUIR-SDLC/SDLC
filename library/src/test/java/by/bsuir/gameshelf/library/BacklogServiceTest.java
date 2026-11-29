package by.bsuir.gameshelf.library;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Path;
import java.time.Clock;
import java.time.Instant;
import java.time.LocalDateTime;
import java.time.ZoneOffset;
import java.util.List;
import java.util.Set;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import by.bsuir.gameshelf.progress.GameStatus;
import by.bsuir.gameshelf.storage.Database;
import by.bsuir.gameshelf.storage.PlaythroughRepository;
import by.bsuir.gameshelf.storage.SessionRepository;
import by.bsuir.gameshelf.storage.SessionRow;

/** REQ-FUNC-010: фильтр, поиск, сортировка, итог оставшихся часов. */
class BacklogServiceTest {

    @TempDir
    Path dir;
    private Database db;
    private GameService games;
    private BacklogService backlog;
    private long frost;
    private long witcher;
    private long done;

    @BeforeEach
    void setUp() {
        db = Database.open(dir.resolve("gs.db"));
        games = new GameService(db, Clock.fixed(Instant.parse("2026-11-26T12:00:00Z"), ZoneOffset.UTC));
        backlog = new BacklogService(db);
        frost = games.add(GameForm.of("Frostbound", 1).withEstimate(40).withStatus(GameStatus.PLAYING), false)
                .addedId().orElseThrow();
        witcher = games.add(GameForm.of("Ведьмак 3", 1).withEstimate(100), false).addedId().orElseThrow();
        done = games.add(GameForm.of("Lantern Keeper", 2).withEstimate(10).withStatus(GameStatus.COMPLETED), false)
                .addedId().orElseThrow();
        games.add(GameForm.of("Endless Arena", 3).withStatus(GameStatus.ON_HOLD), false);
        session(frost, LocalDateTime.of(2026, 11, 20, 19, 0), 750);   // 12,5 ч
    }

    @AfterEach
    void tearDown() {
        db.close();
    }

    private void session(long gameId, LocalDateTime start, int minutes) {
        db.inTransaction(c -> new SessionRepository().insert(c, new SessionRow(0,
                new PlaythroughRepository().current(c, gameId).id(), start, start.plusMinutes(minutes),
                "MANUAL", false)));
    }

    @Test
    void filterByTwoStatusesShowsExactlyThem() {
        List<BacklogItem> items = backlog.list(BacklogFilter.statuses(GameStatus.BACKLOG, GameStatus.PLAYING),
                BacklogSort.TITLE, true);
        assertEquals(List.of(frost, witcher), items.stream().map(BacklogItem::gameId).toList());
        assertTrue(items.stream().allMatch(i -> i.status() == GameStatus.BACKLOG || i.status() == GameStatus.PLAYING));
    }

    @Test
    void searchIgnoresCaseIncludingCyrillic() {
        assertEquals(witcher, backlog.list(BacklogFilter.all().withSearch("ВЕДЬМ"), BacklogSort.TITLE, true)
                .get(0).gameId());
        assertEquals(0, backlog.list(BacklogFilter.all().withSearch("zzz"), BacklogSort.TITLE, true).size());
    }

    @Test
    void platformFilter() {
        BacklogFilter f = new BacklogFilter(Set.of(), Set.of(2L), "");
        assertEquals(List.of(done), backlog.list(f, BacklogSort.TITLE, true).stream().map(BacklogItem::gameId).toList());
    }

    @Test
    void progressColumnsUseFormulasOfReqFunc009() {
        BacklogItem f = backlog.list(BacklogFilter.statuses(GameStatus.PLAYING), BacklogSort.TITLE, true).get(0);
        assertEquals(12.5, f.playedHours(), 1e-9);
        assertEquals(27.5, f.remainingHours().getAsDouble(), 1e-9);
        assertEquals(31, f.progressPercent().getAsInt());
        assertEquals(LocalDateTime.of(2026, 11, 21, 7, 30), f.lastPlayed());
    }

    @Test
    void sortingByRemainingPutsUnknownLast() {
        List<BacklogItem> items = backlog.list(BacklogFilter.all(), BacklogSort.REMAINING, true);
        assertEquals("Endless Arena", items.get(items.size() - 1).title());
        assertEquals(done, items.get(0).gameId());
        List<BacklogItem> desc = backlog.list(BacklogFilter.all(), BacklogSort.REMAINING, false);
        assertEquals(witcher, desc.get(1).gameId());
        for (BacklogSort s : BacklogSort.values()) {
            assertEquals(4, backlog.list(BacklogFilter.all(), s, true).size());
        }
    }

    @Test
    void summaryCountsRemainingAndStatusButtons() {
        BacklogService.Summary s = backlog.summary();
        assertEquals(127.5, s.remainingHours(), 1e-9);   // 27,5 + 100; пройденная игра не входит
        assertEquals(1, s.withoutEstimate());             // «Endless Arena» без оценки
        assertEquals(1, s.countByStatus().get(GameStatus.PLAYING));
        assertEquals(0, s.countByStatus().get(GameStatus.DROPPED));
    }
}
