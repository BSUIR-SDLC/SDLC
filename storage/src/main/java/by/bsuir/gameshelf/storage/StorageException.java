package by.bsuir.gameshelf.storage;

/** Ошибка доступа к базе данных. */
public class StorageException extends RuntimeException {
    public StorageException(String message, Throwable cause) {
        super(message, cause);
    }
}
