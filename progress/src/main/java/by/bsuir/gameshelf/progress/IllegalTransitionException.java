package by.bsuir.gameshelf.progress;

/** Запрещённый переход статуса; статус игры при этом не меняется. */
public class IllegalTransitionException extends RuntimeException {

    private final GameStatus from;
    private final GameStatus to;

    public IllegalTransitionException(GameStatus from, GameStatus to) {
        super("Переход «" + from.title() + "» → «" + to.title() + "» не допускается");
        this.from = from;
        this.to = to;
    }

    public GameStatus from() {
        return from;
    }

    public GameStatus to() {
        return to;
    }
}
