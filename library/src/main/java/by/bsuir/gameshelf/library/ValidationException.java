package by.bsuir.gameshelf.library;

/** Ошибка в поле формы; интерфейс подсвечивает поле field. */
public class ValidationException extends RuntimeException {

    private final String field;

    public ValidationException(String field, String message) {
        super(message);
        this.field = field;
    }

    public String field() {
        return field;
    }
}
