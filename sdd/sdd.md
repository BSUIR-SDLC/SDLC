# Описание дизайна программного обеспечения (SDD)

**Проект:** BudgetTrack – трекер бюджета  
**Версия:** 0.4  
**Автор:** Сокол А. М., гр. 434701  
**Организация:** БГУИР, ФКСиС, кафедра ЭВМ  
**Дата:** 2026-12-10  

## История изменений

| Версия | Дата | Автор | Описание изменений |
| :--- | :--- | :--- | :--- |
| 0.1 | 2026-11-15 | Сокол А. М. | Первичная версия SDD (ЛР №4): стейкхолдеры, viewpoints, представления DV-01..DV-08, ADR-0001..0006 |
| 0.2 | 2026-11-22 | Сокол А. М. | Актуализация после согласования плана v2 и оценки рисков PoC (REQ-POC-001) |
| 0.3 | 2026-12-01 | Сокол А. М. | Интеграция динамических моделей UML 2.5 (ЛР №5: Use Case, Activity, Sequence, State Machine) и ADR-0007 |
| 0.4 | 2026-12-10 | Сокол А. М. | Интеграция статических моделей UML 2.5 (ЛР №6: Class, Component, Deployment), ADR-0008 и сквозной матрицы трассируемости |

## 1. Введение

### 1.1 Назначение документа
Настоящее описание дизайна программного обеспечения (Software Design Description, SDD) определяет архитектуру, декомпозицию на слои и компоненты, модель данных, интерфейсы и ключевые проектные решения настольного приложения **BudgetTrack** («Трекер бюджета»). Документ разработан в соответствии со стандартами **IEEE 1016-2009** и **ISO/IEC/IEEE 42010:2011** и отвечает на вопрос **«КАК»** реализуются требования из спецификации `srs/srs.md` (v0.3).

### 1.2 Область применения
**BudgetTrack** – настольное офлайн-приложение для ОС Windows 10/11 (x64) на языке C++20 с графическим интерфейсом Qt 6 (Widgets, Charts) и локальной базой данных SQLite. Приложение обеспечивает учёт доходов, расходов и переводов по нескольким счетам, автоподсказку категорий, визуализацию бюджета, а также ключевую особенность проекта («изюминку») — контроль лимитов с детерминированным расчётом рекомендуемой дневной суммы и прогнозной даты исчерпания лимита.

### 1.3 Ссылки
- Спецификация требований к ПО BudgetTrack (`srs/srs.md`, v0.3, ISO/IEC/IEEE 29148:2018).
- IEEE 1016-2009 — Systems and software engineering — Software design description.
- ISO/IEC/IEEE 42010:2011 — Systems and software engineering — Architecture description.
- MADR 4.0 — Markdown Architectural Decision Records (`adr/0001..0008-*.md`).
- OMG UML 2.5.1 — Unified Modeling Language (`uml/models/*.puml`).
- Итерационные планы разработки (`sdd/plan-v1.md`, `sdd/plan-v2.md`).

## 2. Обзор дизайна

### 2.1 Задачи стейкхолдеров (Stakeholder Concerns)

| Стейкхолдер | Ключевые интересы (Concerns) | Адресующие точки зрения |
| :--- | :--- | :--- |
| Конечный пользователь | Быстрый ввод операций (<= 15 с), понятный прогноз лимитов, работа без Интернета, полная приватность, защита PIN-кодом и шифрованные бэкапы | Context, Interface, Interaction, Deployment |
| Заказчик (учебный) | Выполнение бизнес-целей BG-1..BG-5, поэтапная поставка в 3 инкремента, нулевой бюджет (CON-6) | Context, Composition, Deployment |
| Разработчик / Архитектор | Изоляция доменной логики от Qt UI для модульного тестирования (REQ-MAINT-001), простая сборка CMake, целостность БД | Composition, Logical, Dependency, Information |
| Преподаватель / Рецензент | Соответствие стандартам IEEE 1016 / ISO 42010 / UML 2.5, обоснованность ADR, сквозная трассируемость требований | Все выбранные точки зрения (DV-01..DV-11) |

### 2.2 Выбранные точки зрения (Selected Viewpoints)
Для описания архитектуры BudgetTrack выбраны 8 базовых точек зрения IEEE 1016 / ISO 42010, дополненные динамическими и статическими представлениями UML 2.5:
1. **Context (DV-01)** — границы системы и взаимодействие с внешними акторами (Пользователь, SQLite, ФС ОС, API НБ РБ).
2. **Composition (DV-02)** — четырёхслойная декомпозиция: Presentation (Qt 6), Application, Domain (`BudgetCore`), Infrastructure.
3. **Information (DV-03)** — реляционная ER-схема локальной БД SQLite в режиме WAL.
4. **Interaction (DV-04)** — сценарии взаимодействия при добавлении расхода, кешировании курсов НБ РБ и расчёте прогноза.
5. **Logical (DV-05, UML Class)** — статическая модель классов ядра, доменных сущностей и портов репозиториев.
6. **Dependency & Component (DV-06, UML Component)** — компонентная архитектура и инверсия зависимостей (DIP).
7. **Deployment (DV-07, UML Deployment)** — физическое развёртывание артефактов на Windows 10/11 x64.
8. **Behavioral / State Dynamics (DV-08..DV-11, UML Use Case / Activity / Sequence / State Machine)** — модели динамического поведения.

## 3. Проектные представления (Design Views)

### DV-01: Контекстное представление (Context View)
Диаграмма: `sdd/diagrams/01-context-architecture.png`.  
Адресует: `CON-1`, `CON-4`, `CON-5`, `CON-9`, `REQ-INT-001`, `REQ-INT-002-2`, `REQ-INT-003`, `REQ-SEC-002`, `REQ-AVAIL-001`.  
Система BudgetTrack функционирует полностью локально на рабочей станции Windows. Единственное внешнее сетевое взаимодействие — опциональный HTTPS-запрос к публичному REST API НБ РБ (`https://api.nbrb.by/exrates/rates`) для загрузки официальных курсов валют с последующим локальным кешированием. Персональные финансовые данные никогда не покидают компьютер пользователя.

### DV-02: Представление композиции слоёв (Composition View)
Диаграмма: `sdd/diagrams/02-layered-composition.png`.  
Адресует: `CON-2`, `CON-3`, `REQ-MAINT-001`, `REQ-PERF-001`, `REQ-PERF-002`.  
Архитектура построена по принципу чистых слоёв (Layered + Dependency Inversion):
- **Presentation (`BudgetTrack.UI`)** — окна и диалоги на Qt 6 Widgets и диаграммы Qt 6 Charts; не содержит бизнес-формул и SQL-запросов.
- **Application (`BudgetTrack.Application`)** — прикладные сервисы сценариев (`TransactionAppService`, `BudgetLimitAppService`, `AnalyticsAppService`, `SecurityAndBackupService`, `CurrencySyncService`).
- **Domain (`BudgetTrack.Core`)** — независимая библиотека на чистом C++20: сущности, объект-значение `Money` (`int64_t`), движок прогноза `BudgetForecastEngine`, подсказчик категорий `CategorySuggester` и абстрактные интерфейсы репозиториев.
- **Infrastructure** — реализации на SQLite (WAL), адаптер CSV, криптографический адаптер (Argon2id + AES-256-GCM), HTTP-клиент НБ РБ (Qt Network) и файловый логгер (`app.log`).

### DV-03: Информационное представление (Information View / ER-схема)
Диаграмма: `sdd/diagrams/03-er-database-schema.png`.  
Адресует: `CON-4`, `REQ-FUNC-001..009`, `REQ-FUNC-016-2`, `REQ-FUNC-017-2`, `REQ-FUNC-018`, `REQ-FUNC-019`, `REQ-REL-001`.  
Локальная БД `%APPDATA%\BudgetTrack\budget.db` работает в режиме `PRAGMA journal_mode=WAL;` и `PRAGMA foreign_keys=ON;`. Содержит 7 таблиц: `accounts`, `categories`, `transactions`, `budget_limits`, `recurring_rules`, `exchange_rates`, `app_settings`. Все денежные суммы хранятся как `INTEGER` в минорных единицах (копейки/центы) для исключения ошибок округления с плавающей точкой.

### DV-04: Представление взаимодействия (Interaction View)
Диаграмма: `sdd/diagrams/04-forecast-and-nbrb-flow.png`.  
Адресует: `BG-2`, `BG-3`, `REQ-FUNC-002`, `REQ-FUNC-007`, `REQ-FUNC-010-3`, `REQ-FUNC-011-3`, `REQ-FUNC-012`, `REQ-INT-002-2`.  
При вводе расхода сначала синхронно выполняется локальная подсказка категории (< 5 мс). При сохранении валютной операции проверяется локальный кеш `exchange_rates`, а сетевой запрос к НБ РБ выполняется только при отсутствии курса и наличии сети. После фиксации транзакции SQLite вызывается `BudgetForecastEngine`, возвращающий статус (`OK` / `WARNING` / `EXCEEDED`), рекомендуемую дневную сумму и прогнозную дату исчерпания лимита.

### DV-05..DV-07: Статические представления UML 2.5 (ЛР №6)
- **DV-05 (Class Diagram):** `uml/diagrams/05-class-diagram.png` — детальная структура классов `BudgetCore`, сервисов и адаптеров.
- **DV-06 (Component Diagram):** `uml/diagrams/06-component-diagram.png` — 7 компонентов с портами и интерфейсами.
- **DV-07 (Deployment Diagram):** `uml/diagrams/07-deployment-diagram.png` — развёртывание исполняемого файла, DLL, локальной БД и внешнего узла `api.nbrb.by`.

### DV-08..DV-11: Динамические представления UML 2.5 (ЛР №5)
- **DV-08 (Use Case):** `uml/diagrams/01-use-case.png` — 16 прецедентов и 3 актора.
- **DV-09 (Activity):** `uml/diagrams/02-activity.png` — алгоритм регистрации расхода с дорожками.
- **DV-10 (Sequence):** `uml/diagrams/03-sequence.png` — обмен сообщениями и жизненный цикл объектов.
- **DV-11 (State Machine):** `uml/diagrams/04-state-machine.png` — автомат состояний лимита категории.

## 4. Архитектурные решения (ADR)

| ID | Название | Статус | Ключевые требования SRS |
| :--- | :--- | :--- | :--- |
| ADR-0001 | Многослойная архитектура и изоляция `BudgetCore` от Qt 6 | accepted | `REQ-MAINT-001`, `CON-2`, `CON-3` |
| ADR-0002 | Локальное хранилище SQLite в режиме WAL | accepted | `CON-4`, `REQ-REL-001`, `REQ-PERF-001`, `REQ-SEC-002` |
| ADR-0003 | Денежные суммы в `int64_t` (копейки) и кеш курсов НБ РБ | accepted | `REQ-FUNC-017-2`, `REQ-INT-002-2`, `REQ-AVAIL-001` |
| ADR-0004 | Защита PIN (Argon2id) и шифрование бэкапов AES-256-GCM | accepted | `REQ-SEC-001-2`, `REQ-SEC-003`, `REQ-SEC-004`, `REQ-FUNC-021` |
| ADR-0005 | Детерминированный движок дневного лимита и прогноза | accepted | `REQ-FUNC-009-2..012`, `REQ-FUNC-018`, `REQ-FUNC-019` |
| ADR-0006 | Воспроизводимая сборка CMake и поставка для Windows x64 | accepted | `CON-1`, `CON-6`, `REQ-INST-001`, `REQ-BUILD-001`, `REQ-COMP-001` |
| ADR-0007 | Моделирование динамического поведения UML 2.5 в PlantUML | accepted | `REQ-CM-001`, `REQ-MAINT-001` |
| ADR-0008 | Статическое моделирование UML 2.5 и сквозная трассируемость | accepted | `REQ-MAINT-001`, `REQ-BUILD-001`, `REQ-INST-001` |

## 5. Сквозная матрица трассируемости (SRS -> SDD -> ADR -> UML)

| Бизнес-цель | Требования SRS | Представления SDD | ADR | Диаграммы UML 2.5 |
| :--- | :--- | :--- | :--- | :--- |
| BG-1 (Единая картина) | REQ-FUNC-001, 003, 004, 013-2 | DV-01, DV-02, DV-03 | ADR-0001, ADR-0002 | UC-01, UC-03, UC-04, UC-12; Class, Component |
| BG-2 (Быстрый ввод <= 15 с) | REQ-FUNC-002, 005, 006, 007, 008, REQ-PERF-002 | DV-02, DV-04 | ADR-0001, ADR-0002 | UC-02, UC-05..07; Activity, Sequence, Class |
| BG-3 (Контроль лимитов и прогноз) | REQ-FUNC-009-2, 010-3, 011-3, 012, 018, 019 | DV-02, DV-03, DV-04 | ADR-0005 | UC-09..11; Activity, Sequence, State Machine, Class |
| BG-4 (Структура и динамика трат) | REQ-FUNC-014, 015, 016-2, 017-2, REQ-INT-002-2 | DV-01, DV-03, DV-04 | ADR-0003 | UC-08, UC-12, UC-13; Class, Component |
| BG-5 (Приватность и 0 руб.) | REQ-SEC-001-2..004, REQ-REL-001, REQ-AVAIL-001, REQ-COMP-001, REQ-INST-001 | DV-01, DV-03, DV-07 | ADR-0002, ADR-0004, ADR-0006 | UC-14..16; Component, Deployment |
