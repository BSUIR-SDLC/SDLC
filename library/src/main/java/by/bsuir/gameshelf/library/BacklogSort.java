package by.bsuir.gameshelf.library;

import java.time.LocalDateTime;
import java.util.Comparator;

/** Сортировка по любому столбцу списка (REQ-FUNC-010). Пустые значения – в конце. */
public enum BacklogSort {
    TITLE(Comparator.comparing(BacklogItem::title, String.CASE_INSENSITIVE_ORDER)),
    PLATFORM(Comparator.comparing(BacklogItem::platform, String.CASE_INSENSITIVE_ORDER)),
    STATUS(Comparator.comparing(BacklogItem::status)),
    PLAYED(Comparator.comparingDouble(BacklogItem::playedHours)),
    ESTIMATE(Comparator.comparing(BacklogItem::estimateHours, Comparator.nullsLast(Comparator.naturalOrder()))),
    PROGRESS(Comparator.comparing(i -> i.progressPercent().isPresent() ? i.progressPercent().getAsInt() : null,
            Comparator.nullsLast(Comparator.<Integer>naturalOrder()))),
    REMAINING(Comparator.comparing(i -> i.remainingHours().isPresent() ? i.remainingHours().getAsDouble() : null,
            Comparator.nullsLast(Comparator.<Double>naturalOrder()))),
    LAST_PLAYED(Comparator.comparing(BacklogItem::lastPlayed,
            Comparator.nullsLast(Comparator.<LocalDateTime>naturalOrder())));

    private final Comparator<BacklogItem> comparator;

    BacklogSort(Comparator<BacklogItem> comparator) {
        this.comparator = comparator;
    }

    public Comparator<BacklogItem> comparator() {
        return comparator.thenComparing(BacklogItem::gameId);
    }
}
