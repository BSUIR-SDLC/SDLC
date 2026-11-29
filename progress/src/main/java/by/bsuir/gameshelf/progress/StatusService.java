package by.bsuir.gameshelf.progress;

import java.sql.Connection;
import java.sql.SQLException;
import java.time.Clock;
import java.time.LocalDateTime;
import java.util.Optional;

import by.bsuir.gameshelf.storage.Database;
import by.bsuir.gameshelf.storage.GameRepository;
import by.bsuir.gameshelf.storage.GameRow;
import by.bsuir.gameshelf.storage.PlaythroughRepository;
import by.bsuir.gameshelf.storage.StatusChangeRepository;

/**
 * Смена статуса с записью в историю (REQ-FUNC-005). Каждая смена – одна транзакция:
 * новый статус игры и строка status_change сохраняются вместе.
 */
public final class StatusService {

    private final Database db;
    private final Clock clock;
    private final StatusPolicy policy = new StatusPolicy();
    private final GameRepository games = new GameRepository();
    private final PlaythroughRepository playthroughs = new PlaythroughRepository();
    private final StatusChangeRepository history = new StatusChangeRepository();

    public StatusService(Database db, Clock clock) {
        this.db = db;
        this.clock = clock;
    }

    public StatusPolicy policy() {
        return policy;
    }

    public GameStatus statusOf(long gameId) {
        return db.read(c -> GameStatus.valueOf(load(c, gameId).status()));
    }

    /** Ручная смена статуса пользователем. */
    public GameStatus change(long gameId, GameStatus to) {
        return db.inTransaction(c -> {
            GameStatus from = GameStatus.valueOf(load(c, gameId).status());
            policy.change(from, to, Trigger.USER);
            apply(c, gameId, from, to);
            return to;
        });
    }

    /**
     * Автопереход при начале сессии, вызывается в транзакции открытия сессии.
     *
     * @return новый статус, если он изменился
     */
    public Optional<GameStatus> onSessionStart(Connection c, long gameId) throws SQLException {
        GameStatus from = GameStatus.valueOf(load(c, gameId).status());
        Optional<GameStatus> to = policy.onSessionStart(from);
        if (to.isPresent()) {
            apply(c, gameId, from, to.get());
        }
        return to;
    }

    /** Повторное прохождение: номер + 1, статус «Играю» (REQ-FUNC-019). */
    public int startReplay(long gameId) {
        return db.inTransaction(c -> {
            GameStatus from = GameStatus.valueOf(load(c, gameId).status());
            policy.change(from, GameStatus.PLAYING, Trigger.REPLAY);
            int next = playthroughs.current(c, gameId).number() + 1;
            playthroughs.insert(c, gameId, next, now());
            apply(c, gameId, from, GameStatus.PLAYING);
            return next;
        });
    }

    private void apply(Connection c, long gameId, GameStatus from, GameStatus to) throws SQLException {
        games.updateStatus(c, gameId, to.name());
        long pt = playthroughs.current(c, gameId).id();
        history.insert(c, new StatusChangeRepository.Row(gameId, pt, from.name(), to.name(), now()));
    }

    private GameRow load(Connection c, long gameId) throws SQLException {
        return games.findById(c, gameId)
                .orElseThrow(() -> new IllegalArgumentException("Игра " + gameId + " не найдена"));
    }

    private LocalDateTime now() {
        return LocalDateTime.now(clock);
    }
}
