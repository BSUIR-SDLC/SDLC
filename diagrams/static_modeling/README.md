# Диаграммы статической структуры Task Manager

Проектная версия 0.4. Автор: Климова Авелина Алексеевна. Дата: 06.12.2026.

Комплект отражает статическую архитектуру Task Manager на основе SDD, ADR и отчёта лабораторной работы № 6. Файл Visio сохранён как исходная ручная компоновка; SVG — семантические сопровождающие представления тех же трёх схем. Пиксельное совпадение Visio и SVG не предполагается.

| Схема | Содержание | SVG | Visio | Исходник SVG |
|---|---|---|---|---|
| А | Диаграмма классов | [TaskManager_Static_Class.svg](TaskManager_Static_Class.svg) | [TaskManager_StaticModeling.vsdx](TaskManager_StaticModeling.vsdx) | [class.puml](sources/class.puml) |
| Б | Диаграмма компонентов | [TaskManager_Static_Component.svg](TaskManager_Static_Component.svg) | [TaskManager_StaticModeling.vsdx](TaskManager_StaticModeling.vsdx) | [component.puml](sources/component.puml) |
| В | Диаграмма развёртывания | [TaskManager_Static_Deployment.svg](TaskManager_Static_Deployment.svg) | [TaskManager_StaticModeling.vsdx](TaskManager_StaticModeling.vsdx) | [deployment.puml](sources/deployment.puml) |

## Содержание моделей

- Диаграмма классов разделяет контроллеры, сервисы, репозитории и сущности; показывает владение задачами, категории, композицию подзадач и правила повторения, а также адаптер уведомлений.
- Диаграмма компонентов показывает границы Qt 6 Widgets и C++20, интерфейсы `IAccount`, `ITask`, `IReminder`, репозитории Qt SQL, SQLite и внешний SMTP-сервер.
- Диаграмма развёртывания размещает `TaskManager`, библиотеки Qt, `taskmanager.db`, конфигурацию и журнал на ПК пользователя; SMTP-сервер остаётся внешним узлом.

## Нотация и проверка

На диаграмме классов `+` и `-` обозначают видимость, закрашенный ромб — композицию, незакрашенный — агрегацию. На диаграмме компонентов интерфейсы показаны «кружками», а `<<external>>` обозначает внешний узел или компонент. На диаграмме развёртывания `<<device>>`, `<<executionEnvironment>>`, `<<artifact>>` и папки отражают физическую поставку и локальные ресурсы.

Исходный VSDX скопирован из рабочего файла без изменения; SHA-256 исходника и репозиторной копии: `e5cd220b3d6c1ac2240d739f92451ff708e0841f97f785d0301636c15feee48b`.

Для повторной генерации SVG используется PlantUML 1.2026.2:

```bash
plantuml -tsvg -o .. sources/*.puml
```

Проверены целостность ZIP-пакета VSDX и наличие трёх страниц, синтаксис трёх PlantUML-моделей, XML SVG и визуальный рендер всех SVG. Проверки приложения и открытие VSDX в настольном Visio этим не подтверждаются.
