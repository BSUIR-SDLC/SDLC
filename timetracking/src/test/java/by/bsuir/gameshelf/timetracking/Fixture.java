package by.bsuir.gameshelf.timetracking;

import java.nio.file.Path;
import java.time.LocalDateTime;

import by.bsuir.gameshelf.progress.StatusService;
import by.bsuir.gameshelf.storage.Database;
import by.bsuir.gameshelf.storage.GameRepository;
import by.bsuir.gameshelf.storage.GameRow;
import by.bsuir.gameshelf.storage.PlaythroughRepository;

/** База во временном каталоге и сервисы поверх неё. */
final class Fixture implements AutoCloseable {

    final MutableClock clock = new MutableClock(LocalDateTime.of(2026, 11, 26, 19, 0));
    final Database db;
    final StatusService statuses;
    final SessionService service;

    Fixture(Path dir) {
        db = Database.open(dir.resolve("gs.db"));
        statuses = new StatusService(db, clock);
        service = new SessionService(db, statuses, new SessionTimer(clock));
    }

    /** Новый экземпляр сервиса над той же базой – как после перезапуска приложения. */
    SessionService restart() {
        return new SessionService(db, statuses, new SessionTimer(clock));
    }

    long game(String title, String status) {
        LocalDateTime t = LocalDateTime.of(2026, 11, 1, 12, 0);
        return db.inTransaction(c -> {
            long id = new GameRepository().insert(c,
                    new GameRow(0, title, 1, status, 40.0, false, 0, null, null, null, t));
            new PlaythroughRepository().insert(c, id, 1, t);
            return id;
        });
    }

    @Override
    public void close() {
        db.close();
    }
}
