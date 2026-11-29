package by.bsuir.gameshelf.storage;

import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;

/** Даты хранятся в базе строками ISO-8601 с точностью до секунды. */
public final class Times {
    private static final DateTimeFormatter F = DateTimeFormatter.ISO_LOCAL_DATE_TIME;

    private Times() {
    }

    public static String format(LocalDateTime t) {
        return t == null ? null : t.withNano(0).format(F);
    }

    public static LocalDateTime parse(String s) {
        return s == null ? null : LocalDateTime.parse(s, F);
    }
}
