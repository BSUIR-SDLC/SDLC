package by.bsuir.gameshelf.progress;

import static by.bsuir.gameshelf.progress.GameStatus.BACKLOG;
import static by.bsuir.gameshelf.progress.GameStatus.COMPLETED;
import static by.bsuir.gameshelf.progress.GameStatus.COMPLETED_100;
import static by.bsuir.gameshelf.progress.GameStatus.DROPPED;
import static by.bsuir.gameshelf.progress.GameStatus.ON_HOLD;
import static by.bsuir.gameshelf.progress.GameStatus.PLAYING;
import static by.bsuir.gameshelf.progress.TransitionRule.FORBIDDEN;
import static by.bsuir.gameshelf.progress.TransitionRule.MANUAL;
import static by.bsuir.gameshelf.progress.TransitionRule.MANUAL_OR_AUTO;
import static by.bsuir.gameshelf.progress.TransitionRule.REPLAY;

import java.util.EnumMap;
import java.util.Map;
import java.util.Optional;

/**
 * Единственное место, где описаны допустимые переходы статусов (таблица 5.2 SRS,
 * SDD 009-state-dynamics, ADR-0009). Класс не зависит от интерфейса и базы данных.
 */
public final class StatusPolicy {

    private static final GameStatus[] ORDER = {BACKLOG, PLAYING, ON_HOLD, COMPLETED, COMPLETED_100, DROPPED};

    /** Строки – «из», столбцы – «в», порядок как в таблице 5.2. */
    private static final TransitionRule[][] TABLE = {
        /* Бэклог   */ {FORBIDDEN, MANUAL_OR_AUTO, MANUAL, MANUAL, FORBIDDEN, MANUAL},
        /* Играю    */ {MANUAL, FORBIDDEN, MANUAL, MANUAL, MANUAL, MANUAL},
        /* Отложено */ {MANUAL, MANUAL_OR_AUTO, FORBIDDEN, MANUAL, FORBIDDEN, MANUAL},
        /* Пройдено */ {FORBIDDEN, REPLAY, FORBIDDEN, FORBIDDEN, MANUAL, FORBIDDEN},
        /* 100 %    */ {FORBIDDEN, REPLAY, FORBIDDEN, FORBIDDEN, FORBIDDEN, FORBIDDEN},
        /* Брошено  */ {MANUAL, MANUAL_OR_AUTO, FORBIDDEN, FORBIDDEN, FORBIDDEN, FORBIDDEN},
    };

    private final Map<GameStatus, Map<GameStatus, TransitionRule>> rules = new EnumMap<>(GameStatus.class);

    public StatusPolicy() {
        for (int i = 0; i < ORDER.length; i++) {
            Map<GameStatus, TransitionRule> row = new EnumMap<>(GameStatus.class);
            for (int j = 0; j < ORDER.length; j++) {
                row.put(ORDER[j], TABLE[i][j]);
            }
            rules.put(ORDER[i], row);
        }
    }

    public TransitionRule rule(GameStatus from, GameStatus to) {
        return rules.get(from).get(to);
    }

    /** Разрешён ли переход для данного события. */
    public boolean allows(GameStatus from, GameStatus to, Trigger trigger) {
        TransitionRule r = rule(from, to);
        return switch (trigger) {
            case USER -> r == MANUAL || r == MANUAL_OR_AUTO;
            case SESSION_START -> r == MANUAL_OR_AUTO;
            case REPLAY -> r == REPLAY;
        };
    }

    /**
     * Проверяет переход и возвращает новый статус.
     *
     * @throws IllegalTransitionException если переход запрещён – статус не меняется
     */
    public GameStatus change(GameStatus from, GameStatus to, Trigger trigger) {
        if (!allows(from, to, trigger)) {
            throw new IllegalTransitionException(from, to);
        }
        return to;
    }

    /** Автопереход при начале сессии: из «Бэклог», «Отложено», «Брошено» – в «Играю». */
    public Optional<GameStatus> onSessionStart(GameStatus current) {
        return allows(current, PLAYING, Trigger.SESSION_START) ? Optional.of(PLAYING) : Optional.empty();
    }

    /** При запуске сессии пройденной игры нужно спросить о повторном прохождении (REQ-FUNC-019). */
    public boolean asksAboutReplay(GameStatus current) {
        return current.completed();
    }
}
