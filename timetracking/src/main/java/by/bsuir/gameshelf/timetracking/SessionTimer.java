package by.bsuir.gameshelf.timetracking;

import java.time.Clock;
import java.time.Duration;
import java.time.LocalDateTime;
import java.util.Optional;

/**
 * Таймер одной активной сессии (REQ-FUNC-006) без работы с базой: только состояние и время.
 * Диаграмма состояний сессии – SDD 009-state-dynamics.
 */
public final class SessionTimer {

    /** Активная сессия. */
    public record Active(long gameId, LocalDateTime start) {
    }

    private final Clock clock;
    private Active active;

    public SessionTimer(Clock clock) {
        this.clock = clock;
    }

    public Optional<Active> active() {
        return Optional.ofNullable(active);
    }

    public boolean isRunningFor(long gameId) {
        return active != null && active.gameId() == gameId;
    }

    /** Запускает отсчёт. Перед запуском другой игры вызывающий обязан остановить текущую. */
    public Active start(long gameId) {
        if (active != null) {
            throw new IllegalStateException("Уже идёт сессия игры " + active.gameId());
        }
        active = new Active(gameId, now());
        return active;
    }

    /** Восстанавливает отсчёт после запуска приложения (сессия уже записана в базе). */
    public void resume(long gameId, LocalDateTime start) {
        active = new Active(gameId, start);
    }

    public Duration elapsed() {
        return active == null ? Duration.ZERO : Duration.between(active.start(), now());
    }

    /** Останавливает отсчёт и возвращает границы сессии. */
    public Active stop() {
        if (active == null) {
            throw new IllegalStateException("Нет активной сессии");
        }
        Active a = active;
        active = null;
        return a;
    }

    public LocalDateTime now() {
        return LocalDateTime.now(clock).withNano(0);
    }
}
