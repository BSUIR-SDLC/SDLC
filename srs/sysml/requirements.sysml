package ParkUchet_Requirements {
    doc /* Бизнес-требования, ключевые требования к системе «ПаркУчёт» и трассировка.
         * Полные формулировки — в srs/srs.md. */

    private import ScalarValues::*;
    private import UiKit::*;

    // ---------- Бизнес-требования ----------
    requirement def <'BR'> BusinessRequirement {
        doc /* Цель заказчика, ради которой создаётся система. */
    }

    requirement businessRequirements : BusinessRequirement {
        requirement <'BR-01'> accurateBilling : BusinessRequirement {
            doc /* Исключить ошибки ручного расчёта стоимости стоянки по тарифу. */
        }
        requirement <'BR-02'> capacityControl : BusinessRequirement {
            doc /* Всегда знать число свободных мест и не принимать машины сверх вместимости. */
        }
        requirement <'BR-03'> fastOperatorWork : BusinessRequirement {
            doc /* Обеспечить быстрое оформление въезда, поиска и выезда на одном рабочем месте. */
        }
        requirement <'BR-04'> reliableHistory : BusinessRequirement {
            doc /* Вести полную и неизменяемую историю завершённых стоянок и полученных сумм. */
        }
        requirement <'BR-05'> lowCostOffline : BusinessRequirement {
            doc /* Внедрение без серверов, внешнего оборудования, Интернета и платных лицензий. */
        }
    }

    // ---------- Ключевые требования к системе ----------
    requirement <'REQ-FUNC-007'> calculateFee {
        doc /* 0 BYN при T <= Tл; иначе число начатых часов * ставка на момент въезда. */
        subject ui : Widget;
        attribute durationMin : Integer;
        attribute freeMinutes : Integer = 10;
        require constraint { durationMin >= 0 }
    }

    requirement <'REQ-FUNC-013'> configureSettings {
        doc /* Оператор задаёт ставку за час, льготный период и вместимость стоянки. */
        subject ui : Widget;
    }

    requirement <'REQ-FUNC-009'> showFreeSpaces {
        doc /* Главное окно постоянно показывает вместимость, занятые и свободные места. */
        subject ui : Widget;
    }

    requirement <'REQ-FUNC-005'> forbidOverCapacity {
        doc /* Система отклоняет регистрацию въезда при нуле свободных мест. */
        subject ui : Widget;
        attribute freeSpaces : Integer;
        require constraint { freeSpaces > 0 }
    }

    requirement <'REQ-FUNC-001'> registerEntry {
        doc /* Регистрация въезда автомобиля: госномер, марка и время въезда. */
        subject ui : Widget;
    }

    requirement <'REQ-FUNC-011'> filterActiveCars {
        doc /* Фильтрация списка автомобилей на стоянке по фрагменту госномера. */
        subject ui : Widget;
    }

    requirement <'REQ-FUNC-012'> keepHistory {
        doc /* Сохранение завершённых стоянок и просмотр истории только для чтения. */
        subject ui : Widget;
    }

    requirement <'REQ-PORT-001'> windowsDesktop {
        doc /* Автономная работа на Windows 10/11 x64 без Интернета и платных лицензий. */
    }

    // ---------- Трассировка бизнес-требований ----------
    dependency from businessRequirements::accurateBilling to calculateFee;
    dependency from businessRequirements::accurateBilling to configureSettings;
    dependency from businessRequirements::capacityControl to showFreeSpaces;
    dependency from businessRequirements::capacityControl to forbidOverCapacity;
    dependency from businessRequirements::fastOperatorWork to registerEntry;
    dependency from businessRequirements::fastOperatorWork to filterActiveCars;
    dependency from businessRequirements::reliableHistory to keepHistory;
    dependency from businessRequirements::lowCostOffline to windowsDesktop;

    // ---------- Удовлетворение требований элементами прототипа GUI ----------
    satisfy calculateFee by ParkUchet_UI::ExitMockup::exitWindow;
    satisfy configureSettings by ParkUchet_UI::SettingsMockup::settingsWindow;
    satisfy showFreeSpaces by ParkUchet_UI::MainMockup::mainWindow.stats;
    satisfy forbidOverCapacity by ParkUchet_UI::MainMockup::mainWindow.workspace.entryCard;
    satisfy registerEntry by ParkUchet_UI::MainMockup::mainWindow.workspace.entryCard;
    satisfy filterActiveCars by ParkUchet_UI::MainMockup::mainWindow.workspace.carsCard;
    satisfy keepHistory by ParkUchet_UI::HistoryMockup::historyWindow;
}
