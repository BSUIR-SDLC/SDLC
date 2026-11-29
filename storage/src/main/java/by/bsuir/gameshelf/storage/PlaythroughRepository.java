package by.bsuir.gameshelf.storage;

import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.sql.Statement;
import java.time.LocalDateTime;

/** Прохождения игры; номер уникален в пределах игры. */
public final class PlaythroughRepository {

    /** Текущее (последнее) прохождение: id и номер. */
    public record Current(long id, int number) {
    }

    public long insert(Connection c, long gameId, int number, LocalDateTime startedAt) throws SQLException {
        String sql = "INSERT INTO playthrough (game_id, number, started_at) VALUES (?,?,?)";
        try (PreparedStatement ps = c.prepareStatement(sql, Statement.RETURN_GENERATED_KEYS)) {
            ps.setLong(1, gameId);
            ps.setInt(2, number);
            ps.setString(3, Times.format(startedAt));
            ps.executeUpdate();
            try (ResultSet keys = ps.getGeneratedKeys()) {
                keys.next();
                return keys.getLong(1);
            }
        }
    }

    public Current current(Connection c, long gameId) throws SQLException {
        String sql = "SELECT id, number FROM playthrough WHERE game_id = ? ORDER BY number DESC LIMIT 1";
        try (PreparedStatement ps = c.prepareStatement(sql)) {
            ps.setLong(1, gameId);
            try (ResultSet rs = ps.executeQuery()) {
                if (!rs.next()) {
                    throw new SQLException("У игры " + gameId + " нет прохождения");
                }
                return new Current(rs.getLong(1), rs.getInt(2));
            }
        }
    }

    /** Номер текущего прохождения каждой игры. */
    public java.util.Map<Long, Integer> currentNumbers(Connection c) throws SQLException {
        java.util.Map<Long, Integer> result = new java.util.HashMap<>();
        try (PreparedStatement ps = c.prepareStatement(
                "SELECT game_id, MAX(number) FROM playthrough GROUP BY game_id");
             ResultSet rs = ps.executeQuery()) {
            while (rs.next()) {
                result.put(rs.getLong(1), rs.getInt(2));
            }
        }
        return result;
    }

    public long gameOf(Connection c, long playthroughId) throws SQLException {
        try (PreparedStatement ps = c.prepareStatement("SELECT game_id FROM playthrough WHERE id = ?")) {
            ps.setLong(1, playthroughId);
            try (ResultSet rs = ps.executeQuery()) {
                if (!rs.next()) {
                    throw new SQLException("Прохождение " + playthroughId + " не найдено");
                }
                return rs.getLong(1);
            }
        }
    }
}
