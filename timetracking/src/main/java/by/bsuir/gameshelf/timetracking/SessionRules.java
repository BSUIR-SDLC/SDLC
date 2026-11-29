package by.bsuir.gameshelf.timetracking;

import java.time.Duration;
import java.time.LocalDate;
import java.time.LocalDateTime;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Правила учёта времени (REQ-FUNC-006, 008, 009; SDD 008-algorithm). */
public final class SessionRules {

    /** Сессии короче 60 с не сохраняются (REQ-FUNC-006). */
    public static final Duration MIN_DURATION = Duration.ofSeconds(60);

    private SessionRules() {
    }

    public static boolean longEnough(LocalDateTime start, LocalDateTime end) {
        return Duration.between(start, end).compareTo(MIN_DURATION) >= 0;
    }

    /**
     * Проверяет, что новая или изменённая сессия не пересекается с другими сессиями игры.
     *
     * @param ignoreId id изменяемой сессии (0 – новая сессия)
     */
    public static void checkNoOverlap(LocalDateTime start, LocalDateTime end, List<PlaySession> existing,
            long ignoreId) {
        for (PlaySession s : existing) {
            if (s.id() != ignoreId && s.overlaps(start, end)) {
                throw new SessionOverlapException(s);
            }
        }
    }

    /** Делит сессию по календарным суткам: 23:30–01:15 → 30 мин и 1 ч 15 мин. */
    public static Map<LocalDate, Duration> splitByDay(LocalDateTime start, LocalDateTime end) {
        Map<LocalDate, Duration> parts = new LinkedHashMap<>();
        LocalDateTime cur = start;
        while (cur.isBefore(end)) {
            LocalDateTime midnight = cur.toLocalDate().plusDays(1).atStartOfDay();
            LocalDateTime partEnd = end.isBefore(midnight) ? end : midnight;
            parts.merge(cur.toLocalDate(), Duration.between(cur, partEnd), Duration::plus);
            cur = partEnd;
        }
        return parts;
    }
}
