/**
 * Mockups – мокапы экранов приложения BudgetTrack на языке SysML v2.
 * Экран – часть типа Window из библиотеки UiKit; вложенные части-элементы
 * переопределяют атрибуты (текст, подпись, относительная ширина).
 * PNG-изображения строятся скриптом srs/tools/sysml2png.py.
 */

/** Экран 1. Разблокировка PIN-кодом (REQ-SEC-001, REQ-SEC-004). */
package UnlockMockup {
    private import UiKit::*;

    part unlockScreen : Window {
        attribute :>> title = "BudgetTrack – вход";
        attribute :>> width = 560;
        attribute :>> status = "Данные хранятся только на этом компьютере";

        part body : Row {
            part leftGap : Column;
            part dialog : Panel {
                attribute :>> weight = 3;
                attribute :>> text = "Введите PIN-код";
                part pin : PasswordField {
                    attribute :>> label = "PIN-код (4–8 цифр)";
                    attribute :>> text = "••••";
                }
                part unlock : Button {
                    attribute :>> text = "Разблокировать";
                    attribute :>> primary = true;
                }
                part forgot : Link {
                    attribute :>> text = "Забыли PIN-код?";
                }
                part error : Label {
                    attribute :>> text = "Неверный PIN-код. Осталось попыток: 3";
                    attribute :>> style = TextStyle::danger;
                }
            }
            part rightGap : Column;
        }
    }
}

/** Экран 2. Обзор (REQ-FUNC-011, REQ-FUNC-012, REQ-FUNC-013, REQ-FUNC-014). */
package DashboardMockup {
    private import UiKit::*;

    part dashboardScreen : Window {
        attribute :>> title = "BudgetTrack – обзор";
        attribute :>> status = "Курсы НБ РБ на 14.11.2026 · Данные сохранены локально";

        part nav : SideBar {
            attribute :>> items = ("Обзор", "Операции", "Категории и лимиты", "Аналитика", "Настройки");
            attribute :>> active = "Обзор";
        }
        part content : Column {
            part toolbar : Row {
                part period : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Бюджетный период";
                    attribute :>> text = "Ноябрь 2026 (01.11 – 30.11)";
                }
                part spacer : Column {
                    attribute :>> weight = 4;
                }
                part add : Button {
                    attribute :>> weight = 2;
                    attribute :>> text = "+ Операция";
                    attribute :>> primary = true;
                }
            }
            part stats : Row {
                part income : StatCard {
                    attribute :>> label = "Доходы за период";
                    attribute :>> text = "2 450,00 BYN";
                    attribute :>> tone = Tone::positive;
                }
                part expenses : StatCard {
                    attribute :>> label = "Расходы за период";
                    attribute :>> text = "1 386,40 BYN";
                    attribute :>> tone = Tone::negative;
                }
                part balance : StatCard {
                    attribute :>> label = "Остаток по счетам";
                    attribute :>> text = "4 212,75 BYN";
                }
                part perDay : StatCard {
                    attribute :>> label = "Можно тратить в день";
                    attribute :>> text = "24,33 BYN";
                    attribute :>> tone = Tone::positive;
                }
            }
            part perDayNote : Label {
                attribute :>> text = "Остаток общего лимита 413,60 BYN ÷ 17 дн. (с 14.11 по 30.11)";
                attribute :>> style = TextStyle::muted;
            }
            part charts : Row {
                part byCategory : Panel {
                    attribute :>> weight = 5;
                    attribute :>> text = "Расходы по категориям";
                    part pie : Chart {
                        attribute :>> kind = ChartKind::pie;
                        attribute :>> values = (520.3, 410.0, 126.5, 49.9, 142.7, 63.0, 74.0);
                        attribute :>> labels = ("Продукты", "Жильё", "Транспорт", "Связь", "Развлечения", "Здоровье", "Одежда");
                        attribute :>> height = 200;
                    }
                }
                part attention : Panel {
                    attribute :>> weight = 5;
                    attribute :>> text = "Лимиты, требующие внимания";
                    part l1 : ProgressBar {
                        attribute :>> text = "Развлечения – 142,70 из 120,00 BYN";
                        attribute :>> value = 119;
                    }
                    part l2 : ProgressBar {
                        attribute :>> text = "Связь – 49,90 из 50,00 BYN";
                        attribute :>> value = 100;
                    }
                    part l3 : ProgressBar {
                        attribute :>> text = "Жильё – 410,00 из 450,00 BYN";
                        attribute :>> value = 91;
                    }
                    part l4 : ProgressBar {
                        attribute :>> text = "Продукты – 520,30 из 600,00 BYN";
                        attribute :>> value = 87;
                    }
                    part l5 : ProgressBar {
                        attribute :>> text = "Транспорт – 126,50 из 150,00 BYN";
                        attribute :>> value = 84;
                    }
                }
            }
            part recent : Panel {
                attribute :>> text = "Последние операции";
                part table : Table {
                    attribute :>> columns = ("Дата", "Категория", "Заметка", "Сумма", "Счёт");
                    part r1 : TableRow { attribute :>> cells = ("14.11.2026", "Продукты", "Евроопт, покупки на неделю", "−32,40 BYN", "Карта"); }
                    part r2 : TableRow { attribute :>> cells = ("13.11.2026", "Транспорт", "Проездной на неделю", "−14,00 BYN", "Карта"); }
                    part r3 : TableRow { attribute :>> cells = ("13.11.2026", "Развлечения", "Кино", "−18,50 BYN", "Наличные"); }
                    part r4 : TableRow { attribute :>> cells = ("12.11.2026", "Подработка", "Проект для заказчика", "+350,00 BYN", "Карта"); }
                }
            }
        }
    }
}

/** Экран 3. Список операций (REQ-FUNC-002 – REQ-FUNC-005, REQ-FUNC-008, REQ-FUNC-016, REQ-FUNC-020). */
package TransactionsMockup {
    private import UiKit::*;

    part transactionsScreen : Window {
        attribute :>> title = "BudgetTrack – операции";
        attribute :>> status = "Курсы НБ РБ на 14.11.2026 · Данные сохранены локально";

        part nav : SideBar {
            attribute :>> items = ("Обзор", "Операции", "Категории и лимиты", "Аналитика", "Настройки");
            attribute :>> active = "Операции";
        }
        part content : Column {
            part filters : Row {
                part search : TextField {
                    attribute :>> weight = 4;
                    attribute :>> label = "Поиск по заметке";
                    attribute :>> text = "Поиск";
                }
                part kind : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Тип";
                    attribute :>> text = "Все операции";
                }
                part category : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Категория";
                    attribute :>> text = "Все категории";
                }
                part account : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Счёт";
                    attribute :>> text = "Все счета";
                }
                part period : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Период";
                    attribute :>> text = "Ноябрь 2026";
                }
            }
            part actions : Row {
                part export : Button {
                    attribute :>> weight = 2;
                    attribute :>> text = "Экспорт CSV";
                }
                part import : Button {
                    attribute :>> weight = 2;
                    attribute :>> text = "Импорт CSV";
                }
                part spacer : Column {
                    attribute :>> weight = 7;
                }
                part add : Button {
                    attribute :>> weight = 2;
                    attribute :>> text = "+ Добавить";
                    attribute :>> primary = true;
                }
            }
            part table : Table {
                attribute :>> columns = ("Дата", "Тип", "Категория", "Заметка", "Сумма", "Счёт", "Действия");
                part r1 : TableRow { attribute :>> cells = ("14.11.2026", "Расход", "Продукты", "Евроопт, покупки на неделю", "−32,40 BYN", "Карта", "Изменить · Удалить"); }
                part r2 : TableRow { attribute :>> cells = ("13.11.2026", "Расход", "Транспорт", "Проездной на неделю", "−14,00 BYN", "Карта", "Изменить · Удалить"); }
                part r3 : TableRow { attribute :>> cells = ("13.11.2026", "Расход", "Развлечения", "Кино", "−18,50 BYN", "Наличные", "Изменить · Удалить"); }
                part r4 : TableRow { attribute :>> cells = ("12.11.2026", "Доход", "Подработка", "Проект для заказчика", "+350,00 BYN", "Карта", "Изменить · Удалить"); }
                part r5 : TableRow { attribute :>> cells = ("11.11.2026", "Расход", "Связь", "Тариф мобильной связи · авто", "−24,95 BYN", "Карта", "Изменить · Удалить"); }
                part r6 : TableRow { attribute :>> cells = ("10.11.2026", "Перевод", "–", "На накопительный счёт", "100,00 BYN", "Карта → Накопит.", "Изменить · Удалить"); }
                part r7 : TableRow { attribute :>> cells = ("09.11.2026", "Расход", "Здоровье", "Аптека", "−23,00 BYN", "Наличные", "Изменить · Удалить"); }
                part r8 : TableRow { attribute :>> cells = ("05.11.2026", "Доход", "Стипендия", "Стипендия за ноябрь", "+180,00 BYN", "Карта", "Изменить · Удалить"); }
            }
            part summary : Label {
                attribute :>> text = "Показано 8 из 63 · Доходы 2 450,00 BYN · Расходы 1 386,40 BYN · Пустой список: «Операций пока нет – добавьте первую»";
                attribute :>> style = TextStyle::muted;
            }
        }
    }
}

/** Экран 4. Форма операции (REQ-FUNC-002, REQ-FUNC-003, REQ-FUNC-007, REQ-FUNC-016, REQ-FUNC-017). */
package TransactionFormMockup {
    private import UiKit::*;

    part formScreen : Window {
        attribute :>> title = "BudgetTrack – новая операция";
        attribute :>> width = 820;
        attribute :>> status = "Поля, отмеченные *, обязательны";

        part content : Panel {
            attribute :>> text = "Новая операция";
            part row1 : Row {
                part kind : Select {
                    attribute :>> weight = 2;
                    attribute :>> label = "Тип *";
                    attribute :>> text = "Расход";
                }
                part amount : TextField {
                    attribute :>> weight = 3;
                    attribute :>> label = "Сумма *";
                    attribute :>> text = "11,00";
                }
                part currency : Select {
                    attribute :>> weight = 2;
                    attribute :>> label = "Валюта *";
                    attribute :>> text = "USD";
                }
                part date : DateField {
                    attribute :>> weight = 3;
                    attribute :>> label = "Дата *";
                    attribute :>> text = "14.11.2026";
                }
            }
            part row2 : Row {
                part category : Select {
                    attribute :>> weight = 4;
                    attribute :>> label = "Категория * (подсказана по слову «Евроопт»)";
                    attribute :>> text = "Продукты";
                }
                part account : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Счёт *";
                    attribute :>> text = "Карта";
                }
            }
            part note : TextField {
                attribute :>> label = "Заметка";
                attribute :>> text = "Евроопт, покупки на неделю";
            }
            part row3 : Row {
                part repeat : Checkbox {
                    attribute :>> weight = 3;
                    attribute :>> text = "Повторять операцию";
                }
                part period : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Периодичность";
                    attribute :>> text = "Каждый месяц";
                }
                part nextDate : DateField {
                    attribute :>> weight = 3;
                    attribute :>> label = "Следующая дата";
                    attribute :>> text = "14.12.2026";
                }
            }
            part rate : Label {
                attribute :>> text = "≈ 32,34 BYN по курсу НБ РБ на 14.11.2026 (1 USD = 2,9400 BYN)";
                attribute :>> style = TextStyle::muted;
            }
            part buttons : Row {
                part gap : Column {
                    attribute :>> weight = 4;
                }
                part cancel : Button {
                    attribute :>> weight = 2;
                    attribute :>> text = "Отмена";
                }
                part saveMore : Button {
                    attribute :>> weight = 3;
                    attribute :>> text = "Сохранить и ещё";
                }
                part save : Button {
                    attribute :>> weight = 2;
                    attribute :>> text = "Сохранить";
                    attribute :>> primary = true;
                }
            }
        }
    }
}

/** Экран 5. Категории и лимиты (REQ-FUNC-006, REQ-FUNC-009, REQ-FUNC-010, REQ-FUNC-012, REQ-FUNC-019). */
package LimitsMockup {
    private import UiKit::*;

    part limitsScreen : Window {
        attribute :>> title = "BudgetTrack – категории и лимиты";
        attribute :>> status = "Курсы НБ РБ на 14.11.2026 · Данные сохранены локально";

        part nav : SideBar {
            attribute :>> items = ("Обзор", "Операции", "Категории и лимиты", "Аналитика", "Настройки");
            attribute :>> active = "Категории и лимиты";
        }
        part content : Column {
            part toolbar : Row {
                part total : TextField {
                    attribute :>> weight = 3;
                    attribute :>> label = "Общий лимит периода, BYN";
                    attribute :>> text = "1 800,00";
                }
                part threshold : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Предупреждать при";
                    attribute :>> text = "80 % лимита";
                }
                part spacer : Column {
                    attribute :>> weight = 2;
                }
                part addCategory : Button {
                    attribute :>> weight = 2;
                    attribute :>> text = "+ Категория";
                }
                part save : Button {
                    attribute :>> weight = 3;
                    attribute :>> text = "Сохранить лимиты";
                    attribute :>> primary = true;
                }
            }
            part overall : ProgressBar {
                attribute :>> text = "Общий лимит: 1 386,40 из 1 800,00 BYN";
                attribute :>> value = 77;
            }
            part panels : Row {
                part limits : Panel {
                    attribute :>> weight = 6;
                    attribute :>> text = "Лимиты по категориям (расходы)";
                    part table : Table {
                        attribute :>> columns = ("Категория", "Лимит", "Потрачено", "Остаток", "Прогноз");
                        part r1 : TableRow { attribute :>> cells = ("Продукты", "600,00", "520,30", "79,70", "до 17.11"); }
                        part r2 : TableRow { attribute :>> cells = ("Жильё", "450,00", "410,00", "40,00", "до 16.11"); }
                        part r3 : TableRow { attribute :>> cells = ("Транспорт", "150,00", "126,50", "23,50", "до 17.11"); }
                        part r4 : TableRow { attribute :>> cells = ("Развлечения", "120,00", "142,70", "−22,70", "превышен"); }
                        part r5 : TableRow { attribute :>> cells = ("Связь", "50,00", "49,90", "0,10", "до 15.11"); }
                        part r6 : TableRow { attribute :>> cells = ("Здоровье", "100,00", "63,00", "37,00", "до 23.11"); }
                        part r7 : TableRow { attribute :>> cells = ("Одежда", "200,00", "74,00", "126,00", "хватит"); }
                    }
                }
                part usage : Panel {
                    attribute :>> weight = 4;
                    attribute :>> text = "Использование лимитов";
                    part u1 : ProgressBar { attribute :>> text = "Продукты – 87 %"; attribute :>> value = 87; }
                    part u2 : ProgressBar { attribute :>> text = "Жильё – 91 %"; attribute :>> value = 91; }
                    part u3 : ProgressBar { attribute :>> text = "Транспорт – 84 %"; attribute :>> value = 84; }
                    part u4 : ProgressBar { attribute :>> text = "Развлечения – 119 %"; attribute :>> value = 119; }
                    part u5 : ProgressBar { attribute :>> text = "Связь – 100 %"; attribute :>> value = 100; }
                    part u6 : ProgressBar { attribute :>> text = "Здоровье – 63 %"; attribute :>> value = 63; }
                    part u7 : ProgressBar { attribute :>> text = "Одежда – 37 %"; attribute :>> value = 37; }
                }
            }
            part note : Label {
                attribute :>> text = "Потрачено – расходы категории в базовой валюте за бюджетный период; переводы между счетами не учитываются.";
                attribute :>> style = TextStyle::muted;
            }
        }
    }
}

/** Экран 6. Аналитика (REQ-FUNC-014, REQ-FUNC-015). */
package AnalyticsMockup {
    private import UiKit::*;

    part analyticsScreen : Window {
        attribute :>> title = "BudgetTrack – аналитика";
        attribute :>> status = "Курсы НБ РБ на 14.11.2026 · Данные сохранены локально";

        part nav : SideBar {
            attribute :>> items = ("Обзор", "Операции", "Категории и лимиты", "Аналитика", "Настройки");
            attribute :>> active = "Аналитика";
        }
        part content : Column {
            part filters : Row {
                part period : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Период";
                    attribute :>> text = "Последние 6 месяцев";
                }
                part category : Select {
                    attribute :>> weight = 3;
                    attribute :>> label = "Категория для графика динамики";
                    attribute :>> text = "Продукты";
                }
                part spacer : Column {
                    attribute :>> weight = 4;
                }
            }
            part charts : Row {
                part monthly : Panel {
                    attribute :>> text = "Расходы по месяцам, BYN";
                    part bars : Chart {
                        attribute :>> kind = ChartKind::bar;
                        attribute :>> values = (1120.0, 1305.0, 1190.0, 1410.0, 1275.0, 1386.4);
                        attribute :>> labels = ("Июн", "Июл", "Авг", "Сен", "Окт", "Ноя");
                    }
                }
                part dynamics : Panel {
                    attribute :>> text = "Динамика категории «Продукты», BYN";
                    part line : Chart {
                        attribute :>> kind = ChartKind::line;
                        attribute :>> values = (480.0, 510.0, 495.0, 540.0, 515.0, 520.3);
                        attribute :>> labels = ("Июн", "Июл", "Авг", "Сен", "Окт", "Ноя");
                    }
                }
            }
            part compare : Panel {
                attribute :>> text = "Сравнение с предыдущим периодом (октябрь – ноябрь)";
                part table : Table {
                    attribute :>> columns = ("Категория", "Октябрь, BYN", "Ноябрь, BYN", "Изменение");
                    part r1 : TableRow { attribute :>> cells = ("Продукты", "515,00", "520,30", "+1 %"); }
                    part r2 : TableRow { attribute :>> cells = ("Жильё", "410,00", "410,00", "0 %"); }
                    part r3 : TableRow { attribute :>> cells = ("Транспорт", "112,00", "126,50", "+13 %"); }
                    part r4 : TableRow { attribute :>> cells = ("Развлечения", "98,40", "142,70", "+45 %"); }
                    part r5 : TableRow { attribute :>> cells = ("Здоровье", "71,00", "63,00", "−11 %"); }
                    part r6 : TableRow { attribute :>> cells = ("Итого расходов", "1 275,00", "1 386,40", "+9 %"); }
                }
            }
        }
    }
}

/** Экран 7. Настройки (REQ-FUNC-017, REQ-FUNC-018, REQ-FUNC-021, REQ-SEC-001, REQ-SEC-003, REQ-SEC-004). */
package SettingsMockup {
    private import UiKit::*;

    part settingsScreen : Window {
        attribute :>> title = "BudgetTrack – настройки";
        attribute :>> status = "Курсы НБ РБ на 14.11.2026 · Данные сохранены локально";

        part nav : SideBar {
            attribute :>> items = ("Обзор", "Операции", "Категории и лимиты", "Аналитика", "Настройки");
            attribute :>> active = "Настройки";
        }
        part content : Column {
            part top : Row {
                part budget : Panel {
                    attribute :>> text = "Бюджет";
                    part currency : Select {
                        attribute :>> label = "Базовая валюта";
                        attribute :>> text = "BYN – белорусский рубль";
                    }
                    part start : Select {
                        attribute :>> label = "Начало бюджетного периода";
                        attribute :>> text = "1-е число месяца";
                    }
                    part threshold : Select {
                        attribute :>> label = "Предупреждать при использовании лимита";
                        attribute :>> text = "80 %";
                    }
                    part save : Button {
                        attribute :>> text = "Сохранить настройки";
                        attribute :>> primary = true;
                    }
                }
                part security : Panel {
                    attribute :>> text = "Безопасность";
                    part usePin : Checkbox {
                        attribute :>> text = "Запрашивать PIN-код при запуске";
                        attribute :>> checked = true;
                    }
                    part changePin : Button {
                        attribute :>> text = "Сменить PIN-код";
                    }
                    part pinNote : Label {
                        attribute :>> text = "PIN-код защищает вход в приложение; файл данных не шифруется.";
                        attribute :>> style = TextStyle::muted;
                    }
                    part resetNote : Label {
                        attribute :>> text = "Если PIN-код забыт, доступ восстанавливается из резервной копии или сбросом с удалением данных.";
                        attribute :>> style = TextStyle::muted;
                    }
                }
            }
            part bottom : Row {
                part data : Panel {
                    attribute :>> text = "Данные";
                    part backupPassword : PasswordField {
                        attribute :>> label = "Пароль резервной копии";
                        attribute :>> text = "••••••••";
                    }
                    part backup : Button {
                        attribute :>> text = "Создать резервную копию";
                    }
                    part restore : Button {
                        attribute :>> text = "Восстановить из копии";
                    }
                    part auto : Checkbox {
                        attribute :>> text = "Автоматическая копия раз в неделю";
                        attribute :>> checked = true;
                    }
                }
                part rates : Panel {
                    attribute :>> text = "Курсы валют";
                    part update : Checkbox {
                        attribute :>> text = "Обновлять курсы НБ РБ при запуске";
                        attribute :>> checked = true;
                    }
                    part last : Label {
                        attribute :>> text = "Последнее обновление: 14.11.2026 09:12";
                        attribute :>> style = TextStyle::muted;
                    }
                    part refresh : Button {
                        attribute :>> text = "Обновить сейчас";
                    }
                }
            }
        }
    }
}

