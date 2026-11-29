package by.bsuir.gameshelf.library;

import java.time.LocalDateTime;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.EnumMap;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

import by.bsuir.gameshelf.progress.GameStatus;
import by.bsuir.gameshelf.progress.PlaytimeCalculator;
import by.bsuir.gameshelf.progress.Progress;
import by.bsuir.gameshelf.storage.Database;
import by.bsuir.gameshelf.storage.GameRepository;
import by.bsuir.gameshelf.storage.GameRow;
import by.bsuir.gameshelf.storage.PlatformRepository;
import by.bsuir.gameshelf.storage.PlaythroughRepository;
import by.bsuir.gameshelf.storage.SessionRepository;
import by.bsuir.gameshelf.storage.SessionRepository.PlaythroughTotal;

/**
 * Данные экрана «Библиотека» (REQ-FUNC-010): строки с расчётом прогресса, фильтр,
 * сортировка, итог оставшихся часов и счётчики на кнопках фильтра.
 */
public final class BacklogService {

    /** Итог под списком. */
    public record Summary(double remainingHours, int withoutEstimate, Map<GameStatus, Integer> countByStatus) {
    }

    private final Database db;

    public BacklogService(Database db) {
        this.db = db;
    }

    /** Все игры с расчётными столбцами (без фильтра). */
    public List<BacklogItem> load() {
        return db.read(c -> {
            Map<Long, String> platformNames = new PlatformRepository().findAll(c);
            Map<Long, Integer> current = new PlaythroughRepository().currentNumbers(c);
            Map<Long, long[]> secs = new HashMap<>();      // [всего, текущее прохождение]
            Map<Long, LocalDateTime> last = new HashMap<>();
            for (PlaythroughTotal t : new SessionRepository().totalsByPlaythrough(c)) {
                long[] s = secs.computeIfAbsent(t.gameId(), k -> new long[2]);
                s[0] += t.seconds();
                if (t.number() == current.getOrDefault(t.gameId(), 1)) {
                    s[1] += t.seconds();
                }
                last.merge(t.gameId(), t.lastEnd(), (a, b) -> a.isAfter(b) ? a : b);
            }
            List<BacklogItem> items = new ArrayList<>();
            for (GameRow g : new GameRepository().findAll(c)) {
                long[] s = secs.getOrDefault(g.id(), new long[2]);
                long pre = g.preTrackedMinutes() * 60L;
                boolean first = current.getOrDefault(g.id(), 1) == 1;
                double played = (s[0] + pre) / 3600.0;
                double currentHours = (s[1] + (first ? pre : 0)) / 3600.0;
                GameStatus status = GameStatus.valueOf(g.status());
                Progress p = PlaytimeCalculator.progress(g.estimateHours(), g.endless(), currentHours, status);
                items.add(new BacklogItem(g.id(), g.title(), g.platformId(), platformNames.get(g.platformId()), status, played,
                        g.estimateHours(), p.percent(), p.remainingHours(), last.get(g.id())));
            }
            return items;
        });
    }

    public List<BacklogItem> list(BacklogFilter filter, BacklogSort sort, boolean ascending) {
        String needle = filter.search() == null ? "" : filter.search().strip().toLowerCase(Locale.ROOT);
        Comparator<BacklogItem> cmp = ascending ? sort.comparator() : sort.comparator().reversed();
        return load().stream()
                .filter(i -> filter.statuses().isEmpty() || filter.statuses().contains(i.status()))
                .filter(i -> filter.platformIds().isEmpty() || filter.platformIds().contains(i.platformId()))
                .filter(i -> needle.isEmpty() || i.title().toLowerCase(Locale.ROOT).contains(needle))
                .sorted(cmp)
                .toList();
    }

    /** Сумма T_ост по играм бэклога с известной оценкой и число игр без оценки. */
    public Summary summary() {
        List<BacklogItem> items = load();
        double remaining = 0;
        int without = 0;
        Map<GameStatus, Integer> counts = new EnumMap<>(GameStatus.class);
        for (GameStatus s : GameStatus.values()) {
            counts.put(s, 0);
        }
        for (BacklogItem i : items) {
            counts.merge(i.status(), 1, Integer::sum);
            if (i.status().inBacklog()) {
                if (i.remainingHours().isPresent()) {
                    remaining += i.remainingHours().getAsDouble();
                } else {
                    without++;
                }
            }
        }
        return new Summary(remaining, without, counts);
    }
}
