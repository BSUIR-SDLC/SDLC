package by.bsuir.gameshelf.storage;

import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.sql.Statement;
import java.sql.Types;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/** Доступ к таблице game. Удаление каскадно удаляет прохождения, сессии и историю статусов. */
public final class GameRepository {

    private static final String COLUMNS = "id, title, platform_id, status, estimate_hours, endless, "
            + "pre_tracked_minutes, exe_path, user_rating, notes, created_at";

    public long insert(Connection c, GameRow g) throws SQLException {
        String sql = "INSERT INTO game (title, platform_id, status, estimate_hours, endless, "
                + "pre_tracked_minutes, exe_path, user_rating, notes, created_at) VALUES (?,?,?,?,?,?,?,?,?,?)";
        try (PreparedStatement ps = c.prepareStatement(sql, Statement.RETURN_GENERATED_KEYS)) {
            bind(ps, g);
            ps.setString(10, Times.format(g.createdAt()));
            ps.executeUpdate();
            try (ResultSet keys = ps.getGeneratedKeys()) {
                keys.next();
                return keys.getLong(1);
            }
        }
    }

    public void update(Connection c, GameRow g) throws SQLException {
        String sql = "UPDATE game SET title = ?, platform_id = ?, status = ?, estimate_hours = ?, endless = ?, "
                + "pre_tracked_minutes = ?, exe_path = ?, user_rating = ?, notes = ? WHERE id = ?";
        try (PreparedStatement ps = c.prepareStatement(sql)) {
            bind(ps, g);
            ps.setLong(10, g.id());
            if (ps.executeUpdate() != 1) {
                throw new SQLException("Игра " + g.id() + " не найдена");
            }
        }
    }

    public void updateStatus(Connection c, long gameId, String status) throws SQLException {
        try (PreparedStatement ps = c.prepareStatement("UPDATE game SET status = ? WHERE id = ?")) {
            ps.setString(1, status);
            ps.setLong(2, gameId);
            ps.executeUpdate();
        }
    }

    public boolean delete(Connection c, long id) throws SQLException {
        try (PreparedStatement ps = c.prepareStatement("DELETE FROM game WHERE id = ?")) {
            ps.setLong(1, id);
            return ps.executeUpdate() == 1;
        }
    }

    public Optional<GameRow> findById(Connection c, long id) throws SQLException {
        try (PreparedStatement ps = c.prepareStatement("SELECT " + COLUMNS + " FROM game WHERE id = ?")) {
            ps.setLong(1, id);
            try (ResultSet rs = ps.executeQuery()) {
                return rs.next() ? Optional.of(map(rs)) : Optional.empty();
            }
        }
    }

    /** Игры с тем же названием (без учёта регистра) и платформой – кандидаты в дубликаты. */
    public List<GameRow> findByTitleAndPlatform(Connection c, String title, long platformId) throws SQLException {
        String sql = "SELECT " + COLUMNS + " FROM game WHERE title = ? COLLATE NOCASE AND platform_id = ?";
        try (PreparedStatement ps = c.prepareStatement(sql)) {
            ps.setString(1, title);
            ps.setLong(2, platformId);
            return list(ps);
        }
    }

    public List<GameRow> findAll(Connection c) throws SQLException {
        try (PreparedStatement ps = c.prepareStatement("SELECT " + COLUMNS + " FROM game ORDER BY id")) {
            return list(ps);
        }
    }

    private static List<GameRow> list(PreparedStatement ps) throws SQLException {
        List<GameRow> result = new ArrayList<>();
        try (ResultSet rs = ps.executeQuery()) {
            while (rs.next()) {
                result.add(map(rs));
            }
        }
        return result;
    }

    private static void bind(PreparedStatement ps, GameRow g) throws SQLException {
        ps.setString(1, g.title());
        ps.setLong(2, g.platformId());
        ps.setString(3, g.status());
        if (g.estimateHours() == null) {
            ps.setNull(4, Types.REAL);
        } else {
            ps.setDouble(4, g.estimateHours());
        }
        ps.setInt(5, g.endless() ? 1 : 0);
        ps.setInt(6, g.preTrackedMinutes());
        ps.setString(7, g.exePath());
        if (g.userRating() == null) {
            ps.setNull(8, Types.INTEGER);
        } else {
            ps.setInt(8, g.userRating());
        }
        ps.setString(9, g.notes());
    }

    private static GameRow map(ResultSet rs) throws SQLException {
        double est = rs.getDouble(5);
        Double estimate = rs.wasNull() ? null : est;
        int rating = rs.getInt(9);
        Integer userRating = rs.wasNull() ? null : rating;
        return new GameRow(rs.getLong(1), rs.getString(2), rs.getLong(3), rs.getString(4), estimate,
                rs.getInt(6) == 1, rs.getInt(7), rs.getString(8), userRating, rs.getString(10),
                Times.parse(rs.getString(11)));
    }
}
