package by.bsuir.gameshelf.timetracking;

import java.time.Duration;
import java.time.LocalDateTime;

/** Завершённая игровая сессия: непрерывный интервал игры в одну игру. */
public record PlaySession(long id, long gameId, LocalDateTime start, LocalDateTime end, SessionSource source) {

    public PlaySession {
        if (!end.isAfter(start)) {
            throw new IllegalArgumentException("Окончание сессии должно быть позже начала");
        }
    }

    public Duration duration() {
        return Duration.between(start, end);
    }

    /** Интервалы [start; end) пересекаются; касание концами пересечением не считается. */
    public boolean overlaps(LocalDateTime otherStart, LocalDateTime otherEnd) {
        return start.isBefore(otherEnd) && otherStart.isBefore(end);
    }
}
