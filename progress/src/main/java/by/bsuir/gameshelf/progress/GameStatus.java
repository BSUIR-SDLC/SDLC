package by.bsuir.gameshelf.progress;

/** Статусы прохождения игры (REQ-FUNC-005, глоссарий проекта). */
public enum GameStatus {
    BACKLOG("Бэклог"),
    PLAYING("Играю"),
    ON_HOLD("Отложено"),
    COMPLETED("Пройдено"),
    COMPLETED_100("Пройдено на 100 %"),
    DROPPED("Брошено");

    private final String title;

    GameStatus(String title) {
        this.title = title;
    }

    public String title() {
        return title;
    }

    /** Игра входит в бэклог: начата или запланирована, но не завершена. */
    public boolean inBacklog() {
        return this == BACKLOG || this == PLAYING || this == ON_HOLD;
    }

    /** Прохождение завершено. */
    public boolean completed() {
        return this == COMPLETED || this == COMPLETED_100;
    }
}
