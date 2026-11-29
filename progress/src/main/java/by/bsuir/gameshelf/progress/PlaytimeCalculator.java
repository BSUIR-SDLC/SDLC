package by.bsuir.gameshelf.progress;

import java.util.OptionalDouble;
import java.util.OptionalInt;

/** Формулы REQ-FUNC-009 (SDD 008-algorithm, приложение Б SRS). */
public final class PlaytimeCalculator {

    private PlaytimeCalculator() {
    }

    /**
     * T_ост = max(0; T_оц − T_факт), прогресс = min(100; round(100 × T_факт / T_оц)).
     *
     * @param estimateHours оценка прохождения T_оц, ч; null – оценки нет
     * @param endless       «бесконечная» игра (оценка не применяется)
     * @param playedHours   время текущего прохождения T_факт, ч
     * @param status        текущий статус: у пройденной игры прогресс 100 %
     */
    public static Progress progress(Double estimateHours, boolean endless, double playedHours, GameStatus status) {
        if (playedHours < 0) {
            throw new IllegalArgumentException("T_факт не может быть отрицательным");
        }
        if (endless || estimateHours == null) {
            return Progress.unknown();
        }
        if (estimateHours <= 0) {
            throw new IllegalArgumentException("T_оц должна быть положительной");
        }
        if (status.completed()) {
            return new Progress(OptionalDouble.of(0), OptionalInt.of(100));
        }
        double remaining = Math.max(0, estimateHours - playedHours);
        int percent = (int) Math.min(100, Math.round(100 * playedHours / estimateHours));
        return new Progress(OptionalDouble.of(remaining), OptionalInt.of(percent));
    }

    /** Минуты в часы с дробной частью. */
    public static double hours(long minutes) {
        return minutes / 60.0;
    }
}
