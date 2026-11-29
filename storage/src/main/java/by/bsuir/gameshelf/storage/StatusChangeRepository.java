package by.bsuir.gameshelf.storage;

import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.time.LocalDateTime;
import java.util.ArrayList;
import java.util.List;

/** История смены статусов: записи только добавляются (SDD, 005-information). */
public final class StatusChangeRepository {

    public record Row(long gameId, long playthroughId, String from, String to, LocalDateTime at) {
    }

    public void insert(Connection c, Row r) throws SQLException {
        String sql = "INSERT INTO status_change (game_id, playthrough_id, from_status, to_status, changed_at) "
                + "VALUES (?,?,?,?,?)";
        try (PreparedStatement ps = c.prepareStatement(sql)) {
            ps.setLong(1, r.gameId());
            ps.setLong(2, r.playthroughId());
            ps.setString(3, r.from());
            ps.setString(4, r.to());
            ps.setString(5, Times.format(r.at()));
            ps.executeUpdate();
        }
    }

    public List<Row> findByGame(Connection c, long gameId) throws SQLException {
        String sql = "SELECT game_id, playthrough_id, from_status, to_status, changed_at FROM status_change "
                + "WHERE game_id = ? ORDER BY id";
        List<Row> result = new ArrayList<>();
        try (PreparedStatement ps = c.prepareStatement(sql)) {
            ps.setLong(1, gameId);
            try (ResultSet rs = ps.executeQuery()) {
                while (rs.next()) {
                    result.add(new Row(rs.getLong(1), rs.getLong(2), rs.getString(3), rs.getString(4),
                            Times.parse(rs.getString(5))));
                }
            }
        }
        return result;
    }
}
