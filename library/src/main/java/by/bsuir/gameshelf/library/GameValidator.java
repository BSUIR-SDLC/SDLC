package by.bsuir.gameshelf.library;

/** Проверка полей игры по REQ-FUNC-001 и REQ-FUNC-011. */
final class GameValidator {

    static final int TITLE_MAX = 200;
    static final int NOTES_MAX = 5000;

    private GameValidator() {
    }

    /** Возвращает название без пробелов по краям или выбрасывает ValidationException. */
    static String validate(GameForm f) {
        String title = f.title() == null ? "" : f.title().strip();
        if (title.isEmpty()) {
            throw new ValidationException("title", "Введите название игры");
        }
        if (title.length() > TITLE_MAX) {
            throw new ValidationException("title", "Название длиннее " + TITLE_MAX + " символов");
        }
        if (f.estimateHours() != null && !f.endless()
                && (f.estimateHours() < 0.5 || f.estimateHours() > 1000)) {
            throw new ValidationException("estimate", "Оценка прохождения – от 0,5 до 1000 ч");
        }
        if (f.preTrackedMinutes() < 0) {
            throw new ValidationException("preTracked", "Время до начала учёта не может быть отрицательным");
        }
        if (f.userRating() != null && (f.userRating() < 1 || f.userRating() > 10)) {
            throw new ValidationException("rating", "Оценка пользователя – от 1 до 10");
        }
        if (f.notes() != null && f.notes().length() > NOTES_MAX) {
            throw new ValidationException("notes", "Заметки длиннее " + NOTES_MAX + " символов");
        }
        return title;
    }
}
