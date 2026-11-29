package by.bsuir.gameshelf.library;

import java.time.LocalDateTime;
import java.util.OptionalDouble;
import java.util.OptionalInt;

import by.bsuir.gameshelf.progress.GameStatus;

/** Строка списка «Библиотека» (столбцы REQ-FUNC-010). */
public record BacklogItem(
        long gameId,
        String title,
        long platformId,
        String platform,
        GameStatus status,
        double playedHours,
        Double estimateHours,
        OptionalInt progressPercent,
        OptionalDouble remainingHours,
        LocalDateTime lastPlayed) {
}
