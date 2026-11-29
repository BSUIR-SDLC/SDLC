package by.bsuir.gameshelf.library;

import by.bsuir.gameshelf.progress.GameStatus;

/**
 * Поля формы «Добавление игры» (REQ-FUNC-001). Обязательны название и платформа,
 * остальные поля могут быть пустыми (null).
 */
public record GameForm(
        String title,
        long platformId,
        GameStatus status,
        Double estimateHours,
        boolean endless,
        int preTrackedMinutes,
        String exePath,
        Integer userRating,
        String notes) {

    /** Минимальная форма: название и платформа, статус «Бэклог». */
    public static GameForm of(String title, long platformId) {
        return new GameForm(title, platformId, GameStatus.BACKLOG, null, false, 0, null, null, null);
    }

    public GameForm withEstimate(double hours) {
        return new GameForm(title, platformId, status, hours, false, preTrackedMinutes, exePath, userRating, notes);
    }

    public GameForm withStatus(GameStatus newStatus) {
        return new GameForm(title, platformId, newStatus, estimateHours, endless, preTrackedMinutes, exePath,
                userRating, notes);
    }

    public GameForm withTitle(String newTitle) {
        return new GameForm(newTitle, platformId, status, estimateHours, endless, preTrackedMinutes, exePath,
                userRating, notes);
    }
}
