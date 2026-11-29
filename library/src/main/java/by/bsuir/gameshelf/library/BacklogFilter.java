package by.bsuir.gameshelf.library;

import java.util.Set;

import by.bsuir.gameshelf.progress.GameStatus;

/**
 * Фильтр списка: множественный выбор статусов и платформ, поиск по подстроке без учёта
 * регистра. Пустое множество означает «все».
 */
public record BacklogFilter(Set<GameStatus> statuses, Set<Long> platformIds, String search) {

    public static BacklogFilter all() {
        return new BacklogFilter(Set.of(), Set.of(), "");
    }

    public static BacklogFilter statuses(GameStatus... s) {
        return new BacklogFilter(Set.of(s), Set.of(), "");
    }

    public BacklogFilter withSearch(String text) {
        return new BacklogFilter(statuses, platformIds, text);
    }
}
