package by.bsuir.gameshelf.storage;

import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.sql.Statement;
import java.time.LocalDateTime;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/** Доступ к таблице play_session. */
public final class SessionRepository {

    private static final String COLUMNS = "s.id, s.playthrough_id, s.start_at, s.end_at, s.source, s.open";

    public long insert(Connection c, SessionRow s) throws SQLException {
        String sql = "INSERT INTO play_session (playthrough_id, start_at, end_at, source, open) VALUES (?,?,?,?,?)";
        try (PreparedStatement ps = c.prepareStatement(sql, Statement.RETURN_GENERATED_KEYS)) {
            ps.setLong(1, s.playthroughId());
            ps.setString(2, Times.format(s.start()));
            ps.setString(3, Times.format(s.end()));
            ps.setString(4, s.source());
            ps.setInt(5, s.open() ? 1 : 0);
            ps.executeUpdate();
            try (ResultSet keys = ps.getGeneratedKeys()) {
                keys.next();
                return keys.getLong(1);
            }
        }
    }

    public void update(Connection c, long id, LocalDateTime start, LocalDateTime end, boolean open)
            throws SQLException {
        String sql = "UPDATE play_session SET start_at = ?, end_at = ?, open = ? WHERE id = ?";
        try (PreparedStatement ps = c.prepareStatement(sql)) {
            ps.setString(1, Times.format(start));
            ps.setString(2, Times.format(end));
            ps.setInt(3, open ? 1 : 0);
            ps.setLong(4, id);
            ps.executeUpdate();
        }
    }

    public boolean delete(Connection c, long id) throws SQLException {
        try (PreparedStatement ps = c.prepareStatement("DELETE FROM play_session WHERE id = ?")) {
            ps.setLong(1, id);
            return ps.executeUpdate() == 1;
        }
    }

    public Optional<SessionRow> findById(Connection c, long id) throws SQLException {
        try (PreparedStatement ps = c.prepareStatement(
                "SELECT " + COLUMNS + " FROM play_session s WHERE s.id = ?")) {
            ps.setLong(1, id);
            List<SessionRow> rows = list(ps);
            return rows.isEmpty() ? Optional.empty() : Optional.of(rows.get(0));
        }
    }

    /** Все сессии игры (всех прохождений) в порядке начала. */
    public List<SessionRow> findByGame(Connection c, long gameId) throws SQLException {
        String sql = "SELECT " + COLUMNS + " FROM play_session s JOIN playthrough p ON p.id = s.playthrough_id "
                + "WHERE p.game_id = ? ORDER BY s.start_at";
        try (PreparedStatement ps = c.prepareStatement(sql)) {
            ps.setLong(1, gameId);
            return list(ps);
        }
    }

    /** Незавершённые сессии (после аварийного завершения приложения). */
    public List<SessionRow> findOpen(Connection c) throws SQLException {
        try (PreparedStatement ps = c.prepareStatement(
                "SELECT " + COLUMNS + " FROM play_session s WHERE s.open = 1")) {
            return list(ps);
        }
    }

    /** Итог по прохождению: секунды завершённых сессий и время окончания последней. */
    public record PlaythroughTotal(long gameId, int number, long seconds, LocalDateTime lastEnd) {
    }

    /** Суммы времени по всем прохождениям всех игр одним запросом (для списка бэклога). */
    public List<PlaythroughTotal> totalsByPlaythrough(Connection c) throws SQLException {
        String sql = "SELECT p.game_id, p.number, "
                + "SUM(CAST(ROUND((julianday(s.end_at) - julianday(s.start_at)) * 86400) AS INTEGER)), "
                + "MAX(s.end_at) FROM play_session s JOIN playthrough p ON p.id = s.playthrough_id "
                + "WHERE s.open = 0 GROUP BY p.game_id, p.number";
        List<PlaythroughTotal> result = new ArrayList<>();
        try (PreparedStatement ps = c.prepareStatement(sql); ResultSet rs = ps.executeQuery()) {
            while (rs.next()) {
                result.add(new PlaythroughTotal(rs.getLong(1), rs.getInt(2), rs.getLong(3),
                        Times.parse(rs.getString(4))));
            }
        }
        return result;
    }

    private static List<SessionRow> list(PreparedStatement ps) throws SQLException {
        List<SessionRow> result = new ArrayList<>();
        try (ResultSet rs = ps.executeQuery()) {
            while (rs.next()) {
                result.add(new SessionRow(rs.getLong(1), rs.getLong(2), Times.parse(rs.getString(3)),
                        Times.parse(rs.getString(4)), rs.getString(5), rs.getInt(6) == 1));
            }
        }
        return result;
    }
}
