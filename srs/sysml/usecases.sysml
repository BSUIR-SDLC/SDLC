package ParkUchet_UseCases {
    doc /* Действующие лица и варианты использования системы «ПаркУчёт»
         * (система учёта автомобилей на платной автостоянке).
         * Автор: Кузьминчук М. Ю., гр. 434701. */

    // ---------- Система и действующее лицо ----------
    part def ParkUchetSystem {
        doc /* Настольное приложение Windows для учёта автомобилей на автостоянке. */
    }
    part def Operator {
        doc /* Оператор смены: регистрирует въезд и выезд, контролирует места,
             * просматривает историю и настраивает тариф и вместимость. */
    }

    // ---------- Варианты использования ----------
    use case def ViewParkingStatus {
        doc /* UC-04. Просмотр вместимости, свободных мест и списка автомобилей на стоянке. */
        subject system : ParkUchetSystem;
        actor operator : Operator;
    }

    use case def CalculateFee {
        doc /* UC-03. Расчёт стоимости стоянки по тарифу на момент въезда. */
        subject system : ParkUchetSystem;
        actor operator : Operator;
    }

    use case def RegisterEntry {
        doc /* UC-01. Регистрация въезда автомобиля (госномер, марка, время въезда). */
        subject system : ParkUchetSystem;
        actor operator : Operator;
        objective {
            doc /* Создана активная сессия стоянки, свободных мест стало на единицу меньше. */
        }
        include use case status : ViewParkingStatus;
    }

    use case def ProcessExit {
        doc /* UC-02. Оформление выезда автомобиля с подтверждением оплаты и переносом в историю. */
        subject system : ParkUchetSystem;
        actor operator : Operator;
        objective {
            doc /* Сессия завершена и сохранена в истории, свободных мест стало на единицу больше. */
        }
        include use case fee : CalculateFee;
    }

    use case def ViewHistory {
        doc /* UC-05. Просмотр журнала завершённых стоянок и итоговой суммы. */
        subject system : ParkUchetSystem;
        actor operator : Operator;
    }

    use case def ConfigureTariff {
        doc /* UC-06. Настройка почасовой ставки (BYN) и длительности льготного периода (мин). */
        subject system : ParkUchetSystem;
        actor operator : Operator;
    }

    use case def ConfigureCapacity {
        doc /* UC-07. Настройка общей вместимости автостоянки. */
        subject system : ParkUchetSystem;
        actor operator : Operator;
    }
}
