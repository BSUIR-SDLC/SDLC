package by.bsuir.gameshelf.timetracking;

/** Сессии одной игры не должны пересекаться по времени (REQ-FUNC-008). */
public class SessionOverlapException extends RuntimeException {

    private final PlaySession conflicting;

    public SessionOverlapException(PlaySession conflicting) {
        super("Сессия пересекается с существующей: " + conflicting.start() + " – " + conflicting.end());
        this.conflicting = conflicting;
    }

    public PlaySession conflicting() {
        return conflicting;
    }
}
