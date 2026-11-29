package by.bsuir.gameshelf.storage;

import java.time.LocalDateTime;

/** Строка таблицы game. Статус хранится именем константы перечисления GameStatus. */
public record GameRow(
        long id,
        String title,
        long platformId,
        String status,
        Double estimateHours,
        boolean endless,
        int preTrackedMinutes,
        String exePath,
        Integer userRating,
        String notes,
        LocalDateTime createdAt) {

    public GameRow withId(long newId) {
        return new GameRow(newId, title, platformId, status, estimateHours, endless,
                preTrackedMinutes, exePath, userRating, notes, createdAt);
    }

    public GameRow withStatus(String newStatus) {
        return new GameRow(id, title, platformId, newStatus, estimateHours, endless,
                preTrackedMinutes, exePath, userRating, notes, createdAt);
    }
}
