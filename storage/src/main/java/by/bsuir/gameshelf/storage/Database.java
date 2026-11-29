package by.bsuir.gameshelf.storage;

import java.nio.file.Path;
import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.SQLException;
import java.sql.Statement;

import org.flywaydb.core.Flyway;

/**
 * Файл базы SQLite в каталоге профиля пользователя (ограничение C-2, ADR-0002).
 * Схема создаётся и обновляется миграциями Flyway; все изменения выполняются в транзакциях
 * (REQ-REL-002).
 */
public final class Database implements AutoCloseable {

    private final String url;
    private final Connection connection;

    private Database(String url) throws SQLException {
        this.url = url;
        this.connection = DriverManager.getConnection(url);
        try (Statement st = connection.createStatement()) {
            st.execute("PRAGMA foreign_keys = ON");
            st.execute("PRAGMA journal_mode = WAL");
        }
    }

    /** Открывает (или создаёт) базу и применяет недостающие миграции. */
    public static Database open(Path file) {
        String url = "jdbc:sqlite:" + file.toAbsolutePath();
        Flyway.configure()
                .dataSource(url, null, null)
                .locations("classpath:db/migration")
                .load()
                .migrate();
        try {
            return new Database(url);
        } catch (SQLException e) {
            throw new StorageException("Не удалось открыть базу " + file, e);
        }
    }

    public String url() {
        return url;
    }

    public Connection connection() {
        return connection;
    }

    /** Выполняет работу в одной транзакции: либо все изменения, либо ни одного. */
    public <T> T inTransaction(SqlWork<T> work) {
        try {
            connection.setAutoCommit(false);
            try {
                T result = work.run(connection);
                connection.commit();
                return result;
            } catch (SQLException | RuntimeException e) {
                connection.rollback();
                throw e;
            } finally {
                connection.setAutoCommit(true);
            }
        } catch (SQLException e) {
            throw new StorageException("Ошибка транзакции", e);
        }
    }

    /** То же для чтения без транзакции. */
    public <T> T read(SqlWork<T> work) {
        try {
            return work.run(connection);
        } catch (SQLException e) {
            throw new StorageException("Ошибка чтения", e);
        }
    }

    @Override
    public void close() {
        try {
            connection.close();
        } catch (SQLException e) {
            throw new StorageException("Ошибка закрытия базы", e);
        }
    }

    @FunctionalInterface
    public interface SqlWork<T> {
        T run(Connection c) throws SQLException;
    }
}
