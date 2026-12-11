/*
 * UiKit — библиотека элементов интерфейса для прототипирования окон
 * настольного приложения «ПаркУчёт» на языке SysML v2.
 *
 * Окно описывается деревом частей (part): контейнеры (Row, Column, Card)
 * задают компоновку, остальные элементы — поля ввода, кнопки, таблицы
 * и карточки показателей. Изображения строятся скриптом srs/tools/sysml2png.mjs.
 */
package UiKit {
    private import ScalarValues::*;

    enum def TextStyle {
        enum title;
        enum normal;
        enum muted;
        enum warning;
    }

    enum def StatTone {
        enum accent;
        enum ok;
        enum warn;
    }

    /* Базовый элемент интерфейса. */
    abstract part def Widget {
        /* Отображаемый текст: надпись, заголовок или пример значения. */
        attribute text : String [0..1];
        /* Относительная ширина элемента внутри строки (Row). */
        attribute weight : Integer default = 1;
    }

    /* Контейнер: размещает вложенные элементы. */
    abstract part def Container :> Widget {
        part children : Widget [0..*];
    }

    /* Окно приложения Windows. */
    part def Window :> Container {
        attribute title : String;
    }

    /* Строка: элементы располагаются слева направо. */
    part def Row :> Container;

    /* Колонка: элементы располагаются сверху вниз; пустая колонка — отступ. */
    part def Column :> Container;

    /* Карточка: контейнер с рамкой, тенью и необязательным заголовком text. */
    part def Card :> Container;

    /* Главное меню окна. */
    part def MenuBar :> Widget {
        attribute items : String [0..*];
        attribute active : String [0..1];
        attribute user : String [0..1];
    }

    /* Текстовая надпись. */
    part def Label :> Widget {
        attribute style : TextStyle default = TextStyle::normal;
    }

    /* Поле ввода: label — подпись над полем, text — пример значения. */
    part def TextField :> Widget {
        attribute label : String [0..1];
    }

    /* Поле ввода времени в формате ЧЧ:ММ. */
    part def TimeField :> TextField;

    /* Кнопка действия. */
    part def Button :> Widget {
        attribute primary : Boolean default = false;
    }

    /* Карточка показателя: label — название, text — значение. */
    part def StatCard :> Widget {
        attribute label : String;
        attribute tone : StatTone default = StatTone::accent;
    }

    /* Строка таблицы. */
    part def TableRow :> Widget {
        attribute cells : String [0..*];
        attribute selected : Boolean default = false;
    }

    /* Таблица данных. */
    part def Table :> Widget {
        attribute columns : String [1..*];
        part rows : TableRow [0..*];
    }
}
