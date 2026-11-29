/*
 * Мокапы окон приложения «ПаркУчёт» (система учёта автомобилей на платной
 * автостоянке) на языке SysML v2.
 * Каждое окно — отдельный пакет с одной частью типа UiKit::Window.
 * PNG-изображения строятся из этой модели скриптом srs/tools/sysml2png.mjs.
 */
package ParkUchet_UI {

    /* Окно 1. Главное окно оператора (UC-01, UC-04; REQ-FUNC-001…005, REQ-FUNC-009…011). */
    package MainMockup {
        private import UiKit::*;

        part mainWindow : Window {
            attribute :>> title = "ПаркУчёт — учёт автомобилей на платной автостоянке";

            part menu : MenuBar {
                attribute :>> items = ("Стоянка", "История", "Настройки", "Справка");
                attribute :>> active = "Стоянка";
                attribute :>> user = "Смена · Оператор";
            }

            part stats : Row {
                part totalPlaces : StatCard {
                    attribute :>> label = "Всего мест";
                    attribute :>> text = "50";
                    attribute :>> tone = StatTone::accent;
                }
                part occupiedPlaces : StatCard {
                    attribute :>> label = "Занято сейчас";
                    attribute :>> text = "3";
                    attribute :>> tone = StatTone::warn;
                }
                part freePlaces : StatCard {
                    attribute :>> label = "Свободно мест";
                    attribute :>> text = "47";
                    attribute :>> tone = StatTone::ok;
                }
            }

            part workspace : Row {
                part carsCard : Card {
                    attribute :>> weight = 3;
                    attribute :>> text = "Автомобили на стоянке";

                    part searchRow : Row {
                        part searchPlate : TextField {
                            attribute :>> weight = 3;
                            attribute :>> label = "Поиск по госномеру (фильтр списка)";
                            attribute :>> text = "";
                        }
                        part resetCol : Column {
                            attribute :>> weight = 1;
                            part spacer : Label {
                                attribute :>> text = "";
                            }
                            part resetBtn : Button {
                                attribute :>> text = "Сбросить";
                            }
                        }
                    }

                    part activeCars : Table {
                        attribute :>> columns = ("Госномер", "Марка", "Въезд", "Длительность", "Тариф");
                        part r1 : TableRow {
                            attribute :>> cells = ("1234 AB-7", "Toyota Camry", "08:15", "2 ч 45 мин", "2,00 BYN/ч");
                            attribute :>> selected = true;
                        }
                        part r2 : TableRow {
                            attribute :>> cells = ("5678 KI-5", "Volkswagen Polo", "09:40", "1 ч 20 мин", "2,00 BYN/ч");
                        }
                        part r3 : TableRow {
                            attribute :>> cells = ("3321 PP-1", "Geely Coolray", "10:30", "0 ч 30 мин", "2,00 BYN/ч");
                        }
                    }

                    part tableActions : Row {
                        part checkoutBtn : Button {
                            attribute :>> weight = 2;
                            attribute :>> text = "Оформить выезд";
                            attribute :>> primary = true;
                        }
                        part historyBtn : Button {
                            attribute :>> text = "История…";
                        }
                        part settingsBtn : Button {
                            attribute :>> text = "Настройки…";
                        }
                    }
                }

                part entryCard : Card {
                    attribute :>> weight = 2;
                    attribute :>> text = "Регистрация въезда";

                    part plateField : TextField {
                        attribute :>> label = "Госномер (2–12 знаков)";
                        attribute :>> text = "0042 MH-7";
                    }
                    part brandField : TextField {
                        attribute :>> label = "Марка автомобиля (1–30 знаков)";
                        attribute :>> text = "Skoda Octavia";
                    }
                    part entryTimeField : TimeField {
                        attribute :>> label = "Время въезда (ЧЧ:ММ, по умолчанию текущее)";
                        attribute :>> text = "11:00";
                    }
                    part registerBtn : Button {
                        attribute :>> text = "Зарегистрировать въезд";
                        attribute :>> primary = true;
                    }
                    part tariffHint : Label {
                        attribute :>> text = "Текущий тариф: 2,00 BYN/ч, льготный период 10 мин";
                        attribute :>> style = TextStyle::muted;
                    }
                    part limitHint : Label {
                        attribute :>> text = "Повторный въезд и въезд при 0 мест отклоняются";
                        attribute :>> style = TextStyle::muted;
                    }
                }
            }
        }
    }

    /* Окно 2. Оформление выезда и расчёт стоимости (UC-02, UC-03; REQ-FUNC-006…008). */
    package ExitMockup {
        private import UiKit::*;

        part exitWindow : Window {
            attribute :>> title = "ПаркУчёт — оформление выезда";

            part carInfoCard : Card {
                attribute :>> text = "Выбранный автомобиль";
                part carSummary : Row {
                    part carPlate : StatCard {
                        attribute :>> label = "Госномер";
                        attribute :>> text = "1234 AB-7";
                        attribute :>> tone = StatTone::accent;
                    }
                    part carBrand : StatCard {
                        attribute :>> label = "Марка";
                        attribute :>> text = "Toyota Camry";
                        attribute :>> tone = StatTone::accent;
                    }
                    part carEntry : StatCard {
                        attribute :>> label = "Время въезда";
                        attribute :>> text = "08:15";
                        attribute :>> tone = StatTone::accent;
                    }
                }
            }

            part detailsRow : Row {
                part calcCard : Card {
                    attribute :>> weight = 3;
                    attribute :>> text = "Параметры расчёта стоимости";

                    part exitTimeField : TimeField {
                        attribute :>> label = "Время выезда (ЧЧ:ММ, не раньше въезда и не позже текущего)";
                        attribute :>> text = "11:00";
                    }
                    part durationLine : Label {
                        attribute :>> text = "Длительность стоянки: 2 ч 45 мин (165 мин)";
                    }
                    part tariffLine : Label {
                        attribute :>> text = "Тариф на момент въезда: 2,00 BYN/ч · льготный период 10 мин";
                    }
                    part ruleLine : Label {
                        attribute :>> text = "К оплате: 3 начатых часа × 2,00 BYN (льготный период не вычитается)";
                        attribute :>> style = TextStyle::muted;
                    }
                }

                part paymentCard : Card {
                    attribute :>> weight = 2;
                    attribute :>> text = "Итого к оплате";

                    part amountCard : StatCard {
                        attribute :>> label = "Сумма стоянки";
                        attribute :>> text = "6,00 BYN";
                        attribute :>> tone = StatTone::ok;
                    }
                    part confirmBtn : Button {
                        attribute :>> text = "Оплата принята — завершить";
                        attribute :>> primary = true;
                    }
                    part cancelBtn : Button {
                        attribute :>> text = "Отмена";
                    }
                    part noteLine : Label {
                        attribute :>> text = "При отмене автомобиль остаётся на стоянке";
                        attribute :>> style = TextStyle::muted;
                    }
                }
            }
        }
    }

    /* Окно 3. История завершённых стоянок (UC-05; REQ-FUNC-012). */
    package HistoryMockup {
        private import UiKit::*;

        part historyWindow : Window {
            attribute :>> title = "ПаркУчёт — история стоянок";

            part menu : MenuBar {
                attribute :>> items = ("Стоянка", "История", "Настройки", "Справка");
                attribute :>> active = "История";
                attribute :>> user = "Смена · Оператор";
            }

            part shiftStats : Row {
                part countCard : StatCard {
                    attribute :>> label = "Завершённых стоянок";
                    attribute :>> text = "4";
                    attribute :>> tone = StatTone::accent;
                }
                part revenueCard : StatCard {
                    attribute :>> label = "Сумма за смену";
                    attribute :>> text = "32,00 BYN";
                    attribute :>> tone = StatTone::ok;
                }
                part avgCard : StatCard {
                    attribute :>> label = "Средняя длительность";
                    attribute :>> text = "3 ч 38 мин";
                    attribute :>> tone = StatTone::accent;
                }
            }

            part historyCard : Card {
                attribute :>> text = "Журнал завершённых стоянок (только чтение)";

                part historyTable : Table {
                    attribute :>> columns = ("Госномер", "Марка", "Въезд", "Выезд", "Длительность", "Тариф", "Сумма, BYN");
                    part h1 : TableRow {
                        attribute :>> cells = ("5678 KI-5", "Volkswagen Polo", "09:40", "11:00", "80 мин", "2,00", "4,00");
                    }
                    part h2 : TableRow {
                        attribute :>> cells = ("0042 MH-7", "Skoda Octavia", "12:05", "12:12", "7 мин", "2,00", "0,00");
                    }
                    part h3 : TableRow {
                        attribute :>> cells = ("3321 PP-1", "Geely Coolray", "13:30", "15:05", "95 мин", "2,00", "4,00");
                    }
                    part h4 : TableRow {
                        attribute :>> cells = ("1234 AB-7", "Toyota Camry", "08:15", "19:45", "690 мин", "2,00", "24,00");
                        attribute :>> selected = true;
                    }
                }

                part footerRow : Row {
                    part readonlyNote : Label {
                        attribute :>> weight = 3;
                        attribute :>> text = "Завершённые записи не редактируются и сохраняются после перезапуска (BR-04)";
                        attribute :>> style = TextStyle::muted;
                    }
                    part closeBtn : Button {
                        attribute :>> weight = 1;
                        attribute :>> text = "Закрыть";
                    }
                }
            }
        }
    }

    /* Окно 4. Настройки тарифа и вместимости (UC-06, UC-07; REQ-FUNC-013, REQ-FUNC-014). */
    package SettingsMockup {
        private import UiKit::*;

        part settingsWindow : Window {
            attribute :>> title = "ПаркУчёт — настройки тарифа и вместимости";

            part menu : MenuBar {
                attribute :>> items = ("Стоянка", "История", "Настройки", "Справка");
                attribute :>> active = "Настройки";
                attribute :>> user = "Смена · Оператор";
            }

            part contentRow : Row {
                part paramsCard : Card {
                    attribute :>> weight = 3;
                    attribute :>> text = "Параметры автостоянки";

                    part capacityField : TextField {
                        attribute :>> label = "Вместимость стоянки, мест (от 1 до 10 000)";
                        attribute :>> text = "50";
                    }
                    part tariffRow : Row {
                        part rateField : TextField {
                            attribute :>> label = "Ставка за час, BYN (0,01–1000,00)";
                            attribute :>> text = "2,00";
                        }
                        part graceField : TextField {
                            attribute :>> label = "Льготный период, мин (0–60)";
                            attribute :>> text = "10";
                        }
                    }
                    part btnRow : Row {
                        part saveBtn : Button {
                            attribute :>> text = "Сохранить настройки";
                            attribute :>> primary = true;
                        }
                        part cancelBtn : Button {
                            attribute :>> text = "Отмена";
                        }
                    }
                }

                part rulesCard : Card {
                    attribute :>> weight = 2;
                    attribute :>> text = "Правила применения";

                    part p1 : Label {
                        attribute :>> text = "Новый тариф действует только для машин,";
                    }
                    part p2 : Label {
                        attribute :>> text = "въехавших после сохранения настроек.";
                    }
                    part p3 : Label {
                        attribute :>> text = "Вместимость не может быть меньше числа";
                    }
                    part p4 : Label {
                        attribute :>> text = "автомобилей на стоянке (сейчас занято: 3).";
                    }
                    part p5 : Label {
                        attribute :>> text = "Свободные места пересчитываются сразу.";
                        attribute :>> style = TextStyle::muted;
                    }
                }
            }
        }
    }
}
