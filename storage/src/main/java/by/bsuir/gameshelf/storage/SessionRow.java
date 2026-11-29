package by.bsuir.gameshelf.storage;

import java.time.LocalDateTime;

/** Строка таблицы play_session; open = 1 у активной сессии таймера (REQ-REL-001). */
public record SessionRow(
        long id,
        long playthroughId,
        LocalDateTime start,
        LocalDateTime end,
        String source,
        boolean open) {
}
