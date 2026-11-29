package by.bsuir.gameshelf.timetracking;

import java.sql.Connection;
import java.sql.SQLException;
import java.time.Duration;
import java.time.LocalDateTime;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

import by.bsuir.gameshelf.progress.GameStatus;
import by.bsuir.gameshelf.progress.StatusService;
import by.bsuir.gameshelf.storage.Database;
import by.bsuir.gameshelf.storage.PlaythroughRepository;
import by.bsuir.gameshelf.storage.SessionRepository;
import by.bsuir.gameshelf.storage.SessionRow;

/**
 * Сервис учёта сессий: таймер (REQ-FUNC-006), ручная корректировка (REQ-FUNC-008),
 * сохранение активной сессии раз в 60 с и восстановление после сбоя (REQ-REL-001).
 * Последовательность вызовов при запуске таймера – диаграмма SDD 007-interaction, сценарий 1.
 */
public final class SessionService {

    /** Ответ на запуск таймера. */
    public enum StartResult {
        /** Сессия начата. */
        STARTED,
        /** Идёт сессия другой игры – нужно подтверждение её остановки. */
        NEEDS_CONFIRMATION,
        /** Игра пройдена – нужно выбрать: повторное прохождение или запись без смены статуса. */
        ASK_REPLAY,
        /** Сессия этой игры уже идёт. */
        ALREADY_RUNNING
    }

    /** Выбор пользователя для пройденной игры (REQ-FUNC-019). */
    public enum ReplayChoice { NOT_ASKED, START_REPLAY, KEEP_STATUS }

    /** Итог остановки: сохранена или отброшена как слишком короткая. */
    public record StopResult(boolean saved, Duration duration) {
    }

    private final Database db;
    private final StatusService statuses;
    private final SessionTimer timer;
    private final SessionRepository sessions = new SessionRepository();
    private final PlaythroughRepository playthroughs = new PlaythroughRepository();
    private long openRowId;

    public SessionService(Database db, StatusService statuses, SessionTimer timer) {
        this.db = db;
        this.statuses = statuses;
        this.timer = timer;
    }

    public SessionTimer timer() {
        return timer;
    }

    public StartResult start(long gameId, boolean stopOtherConfirmed, ReplayChoice choice) {
        if (timer.isRunningFor(gameId)) {
            return StartResult.ALREADY_RUNNING;
        }
        if (timer.active().isPresent() && !stopOtherConfirmed) {
            return StartResult.NEEDS_CONFIRMATION;
        }
        GameStatus status = statuses.statusOf(gameId);
        if (statuses.policy().asksAboutReplay(status) && choice == ReplayChoice.NOT_ASKED) {
            return StartResult.ASK_REPLAY;
        }
        if (timer.active().isPresent()) {
            stop();
        }
        if (choice == ReplayChoice.START_REPLAY) {
            statuses.startReplay(gameId);
        }
        SessionTimer.Active a = timer.start(gameId);
        openRowId = db.inTransaction(c -> {
            long pt = playthroughs.current(c, gameId).id();
            long id = sessions.insert(c, new SessionRow(0, pt, a.start(), a.start(), SessionSource.TIMER.name(), true));
            statuses.onSessionStart(c, gameId);
            return id;
        });
        return StartResult.STARTED;
    }

    /** Записывает текущее время окончания активной сессии; вызывается раз в 60 с. */
    public void checkpoint() {
        timer.active().ifPresent(a -> db.inTransaction(c -> {
            sessions.update(c, openRowId, a.start(), timer.now(), true);
            return null;
        }));
    }

    public StopResult stop() {
        SessionTimer.Active a = timer.stop();
        LocalDateTime end = timer.now();
        Duration d = Duration.between(a.start(), end);
        boolean keep = SessionRules.longEnough(a.start(), end);
        db.inTransaction(c -> {
            if (keep) {
                sessions.update(c, openRowId, a.start(), end, false);
            } else {
                sessions.delete(c, openRowId);
            }
            return null;
        });
        return new StopResult(keep, d);
    }

    /**
     * При запуске приложения закрывает сессии, оставшиеся открытыми после сбоя,
     * по последней сохранённой отметке времени.
     *
     * @return число восстановленных сессий
     */
    public int recoverAfterCrash() {
        return db.inTransaction(c -> {
            int saved = 0;
            for (SessionRow r : sessions.findOpen(c)) {
                if (SessionRules.longEnough(r.start(), r.end())) {
                    sessions.update(c, r.id(), r.start(), r.end(), false);
                    saved++;
                } else {
                    sessions.delete(c, r.id());
                }
            }
            return saved;
        });
    }

    /** Ручное добавление сессии с началом и окончанием. */
    public PlaySession addManual(long gameId, LocalDateTime start, LocalDateTime end) {
        PlaySession candidate = new PlaySession(0, gameId, start, end, SessionSource.MANUAL);
        return db.inTransaction(c -> {
            SessionRules.checkNoOverlap(start, end, load(c, gameId), 0);
            long pt = playthroughs.current(c, gameId).id();
            long id = sessions.insert(c, new SessionRow(0, pt, start, end, SessionSource.MANUAL.name(), false));
            return new PlaySession(id, gameId, candidate.start(), candidate.end(), candidate.source());
        });
    }

    /** Ручное добавление сессии по началу и длительности. */
    public PlaySession addManual(long gameId, LocalDateTime start, Duration duration) {
        return addManual(gameId, start, start.plus(duration));
    }

    public PlaySession edit(long sessionId, LocalDateTime start, LocalDateTime end) {
        return db.inTransaction(c -> {
            SessionRow row = sessions.findById(c, sessionId)
                    .orElseThrow(() -> new IllegalArgumentException("Сессия " + sessionId + " не найдена"));
            if (row.open()) {
                throw new IllegalStateException("Активную сессию изменять нельзя");
            }
            long gameId = playthroughs.gameOf(c, row.playthroughId());
            PlaySession edited = new PlaySession(sessionId, gameId, start, end, SessionSource.valueOf(row.source()));
            SessionRules.checkNoOverlap(start, end, load(c, gameId), sessionId);
            sessions.update(c, sessionId, start, end, false);
            return edited;
        });
    }

    public boolean delete(long sessionId) {
        return db.inTransaction(c -> sessions.delete(c, sessionId));
    }

    /** Завершённые сессии игры (история в карточке игры, REQ-FUNC-011). */
    public List<PlaySession> sessionsOf(long gameId) {
        return db.read(c -> load(c, gameId));
    }

    /** Суммарное время всех завершённых сессий игры. */
    public Duration totalPlayed(long gameId) {
        return sessionsOf(gameId).stream().map(PlaySession::duration).reduce(Duration.ZERO, Duration::plus);
    }

    public Optional<SessionTimer.Active> active() {
        return timer.active();
    }

    private List<PlaySession> load(Connection c, long gameId) throws SQLException {
        List<PlaySession> result = new ArrayList<>();
        for (SessionRow r : sessions.findByGame(c, gameId)) {
            if (!r.open()) {
                result.add(new PlaySession(r.id(), gameId, r.start(), r.end(), SessionSource.valueOf(r.source())));
            }
        }
        return result;
    }
}
