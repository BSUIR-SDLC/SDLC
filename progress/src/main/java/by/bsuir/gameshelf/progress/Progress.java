package by.bsuir.gameshelf.progress;

import java.util.OptionalDouble;
import java.util.OptionalInt;

/**
 * Результат расчёта по игре: оставшееся время T_ост (ч) и прогресс (%).
 * Для игр без оценки и «бесконечных» значения не выводятся (пустые).
 */
public record Progress(OptionalDouble remainingHours, OptionalInt percent) {

    static Progress unknown() {
        return new Progress(OptionalDouble.empty(), OptionalInt.empty());
    }
}
