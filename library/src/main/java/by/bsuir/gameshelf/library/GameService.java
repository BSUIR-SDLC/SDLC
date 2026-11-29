package by.bsuir.gameshelf.library;

import java.time.Clock;
import java.time.LocalDateTime;
import java.util.List;
import java.util.Optional;

import by.bsuir.gameshelf.progress.GameStatus;
import by.bsuir.gameshelf.storage.Database;
import by.bsuir.gameshelf.storage.GameRepository;
import by.bsuir.gameshelf.storage.GameRow;
import by.bsuir.gameshelf.storage.PlatformRepository;
import by.bsuir.gameshelf.storage.PlaythroughRepository;
import by.bsuir.gameshelf.storage.StatusChangeRepository;

/**
 * Ведение библиотеки: добавление (REQ-FUNC-001), редактирование и удаление (REQ-FUNC-004).
 * Ход добавления показан на диаграмме активности «Добавление игры» (SDD 008-algorithm).
 */
public final class GameService {

    /** Результат добавления: id новой игры или найденный дубликат, требующий подтверждения. */
    public record AddResult(Optional<Long> addedId, Optional<Long> duplicateOf) {

        static AddResult added(long id) {
            return new AddResult(Optional.of(id), Optional.empty());
        }

        static AddResult duplicate(long existingId) {
            return new AddResult(Optional.empty(), Optional.of(existingId));
        }

        public boolean needsConfirmation() {
            return duplicateOf.isPresent();
        }
    }

    private final Database db;
    private final Clock clock;
    private final GameRepository games = new GameRepository();
    private final PlatformRepository platforms = new PlatformRepository();
    private final PlaythroughRepository playthroughs = new PlaythroughRepository();
    private final StatusChangeRepository history = new StatusChangeRepository();

    public GameService(Database db, Clock clock) {
        this.db = db;
        this.clock = clock;
    }

    /**
     * Добавляет игру. При совпадении названия и платформы игра не добавляется, пока
     * пользователь не подтвердит дубликат (duplicateConfirmed = true).
     */
    public AddResult add(GameForm form, boolean duplicateConfirmed) {
        String title = GameValidator.validate(form);
        GameStatus status = form.status() == null ? GameStatus.BACKLOG : form.status();
        LocalDateTime now = LocalDateTime.now(clock);
        return db.inTransaction(c -> {
            if (!platforms.exists(c, form.platformId())) {
                throw new ValidationException("platform", "Выберите платформу из справочника");
            }
            List<GameRow> same = games.findByTitleAndPlatform(c, title, form.platformId());
            if (!same.isEmpty() && !duplicateConfirmed) {
                return AddResult.duplicate(same.get(0).id());
            }
            long id = games.insert(c, row(0, title, form, status, now));
            long pt = playthroughs.insert(c, id, 1, now);
            history.insert(c, new StatusChangeRepository.Row(id, pt, null, status.name(), now));
            return AddResult.added(id);
        });
    }

    /** Изменяет поля игры; статус меняется только через StatusService (переходы таблицы 5.2). */
    public void update(long id, GameForm form) {
        String title = GameValidator.validate(form);
        db.inTransaction(c -> {
            GameRow old = games.findById(c, id)
                    .orElseThrow(() -> new IllegalArgumentException("Игра " + id + " не найдена"));
            if (!platforms.exists(c, form.platformId())) {
                throw new ValidationException("platform", "Выберите платформу из справочника");
            }
            games.update(c, row(id, title, form, GameStatus.valueOf(old.status()), old.createdAt()));
            return null;
        });
    }

    /** Удаляет игру вместе с сессиями и историей; вызывается после подтверждения в диалоге. */
    public boolean delete(long id) {
        return db.inTransaction(c -> games.delete(c, id));
    }

    public Optional<GameRow> find(long id) {
        return db.read(c -> games.findById(c, id));
    }

    private static GameRow row(long id, String title, GameForm f, GameStatus status, LocalDateTime created) {
        return new GameRow(id, title, f.platformId(), status.name(), f.endless() ? null : f.estimateHours(),
                f.endless(), f.preTrackedMinutes(), f.exePath(), f.userRating(), f.notes(), created);
    }
}
