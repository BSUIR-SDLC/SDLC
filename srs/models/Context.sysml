/**
 * Контекст системы BudgetTrack и карта переходов между экранами.
 * PNG-изображения строятся из этой модели: srs/tools/sysml2png.py.
 */
package BudgetTrackContext {
    part def Person;
    part def DesktopApplication;
    part def LocalDatabase;
    part def FileStorage;
    part def ExternalService;

    /** Контекстная диаграмма: система, пользователь, локальные хранилища и внешний сервис. */
    part systemContext {
        part user : Person {
            doc /* Пользователь */
        }
        part app : DesktopApplication {
            doc /* BudgetTrack (C++, Qt 6) */
        }
        part database : LocalDatabase {
            doc /* SQLite (файл данных) */
        }
        part files : FileStorage {
            doc /* Файловая система (CSV, резервные копии) */
        }
        part nbrbApi : ExternalService {
            doc /* API курсов НБ РБ (api.nbrb.by) */
        }

        connection ui connect user to app {
            doc /* вводит операции, лимиты; смотрит обзор и графики */
        }
        connection storage connect app to database {
            doc /* SQL: счета, операции, категории, лимиты */
        }
        connection exchange connect app to files {
            doc /* экспорт и импорт CSV, резервные копии */
        }
        connection rates connect app to nbrbApi {
            doc /* HTTPS, JSON: официальные курсы валют */
        }
    }

    item def Unlocked;
    item def Locked;
    item def OpenDashboard;
    item def OpenTransactions;
    item def OpenLimits;
    item def OpenAnalytics;
    item def OpenSettings;
    item def AddOrEdit;
    item def SavedOrCancelled;

    /** Карта экранов: состояния – экраны, переходы – действия пользователя. */
    state def ScreenFlow {
        entry; then unlock;

        state unlock {
            doc /* Разблокировка PIN-кодом */
        }
        state dashboard {
            doc /* Обзор */
        }
        state transactions {
            doc /* Операции */
        }
        state transactionForm {
            doc /* Форма операции */
        }
        state limits {
            doc /* Категории и лимиты */
        }
        state analytics {
            doc /* Аналитика */
        }
        state settings {
            doc /* Настройки */
        }

        transition unlockApp first unlock accept Unlocked then dashboard;
        transition toTransactions first dashboard accept OpenTransactions then transactions;
        transition toLimits first dashboard accept OpenLimits then limits;
        transition toAnalytics first dashboard accept OpenAnalytics then analytics;
        transition toSettings first dashboard accept OpenSettings then settings;
        transition transactionsToDashboard first transactions accept OpenDashboard then dashboard;
        transition limitsToDashboard first limits accept OpenDashboard then dashboard;
        transition analyticsToDashboard first analytics accept OpenDashboard then dashboard;
        transition settingsToDashboard first settings accept OpenDashboard then dashboard;
        transition openForm first transactions accept AddOrEdit then transactionForm;
        transition closeForm first transactionForm accept SavedOrCancelled then transactions;
        transition addFromDashboard first dashboard accept AddOrEdit then transactionForm;
        transition lockApp first settings accept Locked then unlock;
    }
}

