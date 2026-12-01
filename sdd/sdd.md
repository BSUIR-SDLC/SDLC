# Описание дизайна программного обеспечения

Для системы бронирования билетов «EasyTicket»

Версия 0.4

Подготовил Питковский В.В.

БГУИР, группа 439401

27.11.2026

## Оглавление

<!-- TOC -->
* [1. Введение](#1-introduction)
  * [1.1 Назначение документа](#11-document-purpose)
  * [1.2 Область применения](#12-subject-scope)
  * [1.3 Определения, акронимы и сокращения](#13-definitions-acronyms-and-abbreviations)
  * [1.4 Ссылки](#14-references)
  * [1.5 Обзор документа](#15-document-overview)
* [2. Обзор дизайна](#2-design-overview)
  * [2.1 Задачи стейкхолдеров](#21-stakeholder-concerns)
  * [2.2 Выбранные точки зрения](#22-selected-viewpoints)
* [3. Проектные представления](#3-design-views)
* [4. Решения](#4-decisions)
* [5. Приложения](#5-appendixes)
<!-- TOC -->

## История изменений

| Name | Date | Reason For Changes | Version |
|------|------|--------------------|---------|
| Питковский В.В. | 01.11.2026 | Первоначальная версия на основе согласованного SRS | 0.1 |
| Питковский В.В. | 07.11.2026 | Добавлена функция REQ-FUNC-015 (возврат билета), обновлена трассировка | 0.2 |
| Питковский В.В. | 12.11.2026 | Добавлены UML-представления: варианты использования, активность, состояния, последовательность (DV-013…DV-016) | 0.3 |
| Питковский В.В. | 27.11.2026 | Добавлены UML-представления статической структуры: классы, компоненты, развёртывание (DV-017…DV-019); уточнены DV-004, DV-005, DV-007, DV-009 по реализации итерации 2 (схема зала, корзина, бронь) | 0.4 |

---

## 1. Введение {#1-introduction}

Документ описывает проектное решение системы бронирования билетов «EasyTicket» версии 0.1 на основании согласованной спецификации требований `srs/srs.md`. Он определяет архитектуру, основные проектные представления и принятые решения, а также содержит приоритеты функций и план их реализации по итерациям (`sdd/plan.md`).

### 1.1 Назначение документа {#11-document-purpose}

SDD объясняет, **КАК** будет реализована система, описанная в SRS. Документ используется разработчиками для реализации, тестировщиками для планирования проверок, Заказчиком для понимания состава и сроков работ и преподавателем для оценки архитектурных решений. Связанные документы: SRS (`srs/srs.md`), модель SysML v2 (`srs/model/easyticket.sysml`), протоколы архитектурных решений (`adr/`).

### 1.2 Область применения {#12-subject-scope}

**Система:** web-приложение «EasyTicket», версия 0.1.

**Назначение:** продажа билетов на мероприятия небольших театров и концертных залов с выбором места на схеме, временной бронью на 10 минут, электронным билетом с подписанным QR-кодом, проверкой билета на входе и панелью администратора.

**Входит в дизайн:** REST API, web-интерфейс, база данных, генерация QR-кодов, отправка писем через mock SMTP, служебные функции (вход, мероприятия, статистика, отмена броней), запуск в Docker.

**Не входит:** реальная оплата, возвраты, мобильное приложение, регистрация покупателей, внешние интеграции с платёжными системами (см. SRS, раздел 1.2).

### 1.3 Определения, акронимы и сокращения {#13-definitions-acronyms-and-abbreviations}

| Term | Definition |
|------|------------|
| ADR | Architectural Decision Record — протокол архитектурного решения |
| API | Application Programming Interface — набор определений и протоколов для создания и интеграции прикладного ПО |
| HMAC | Hash-based Message Authentication Code — код аутентификации сообщения на основе хеш-функции |
| ORM | Object-Relational Mapping — отображение объектов на реляционные таблицы |
| Outbox | Таблица исходящих писем, из которой фоновый процесс отправляет почту с повторными попытками |
| SDD | Software Design Document — документ, описывающий дизайн программного обеспечения |
| SRS | Software Requirements Specification — спецификация требований к ПО |
| TTL | Time To Live — время жизни записи (здесь: время жизни брони) |

### 1.4 Ссылки {#14-references}

| Ссылка | Тип | Расположение |
|--------|-----|--------------|
| Спецификация требований к ПО «EasyTicket», версия 0.1 | Нормативная | `srs/srs.md` |
| Модель системы SysML v2 | Справочная | `srs/model/easyticket.sysml` |
| Протоколы архитектурных решений ADR-0001 … ADR-0007 | Нормативная | `adr/` |
| UML-модели | Нормативная | `docs/use-cases.md`, `docs/uml.md`, `docs/structure.md`, `uml/` |
| Глоссарий и дополнительные спецификации | Нормативная | `docs/glossary.md`, `docs/supplementary-spec.md` |
| План реализации по итерациям | Нормативная | `sdd/plan.md` |
| ISO/IEC/IEEE 42010. Architecture description | Справочная | Стандарт |
| MADR — Markdown Architectural Decision Records | Справочная | https://adr.github.io/madr/ |

### 1.5 Обзор документа {#15-document-overview}

Раздел 2 определяет стейкхолдеров и выбранные точки зрения. Раздел 3 содержит проектные представления с идентификаторами `DV-NNN` и ссылками на требования SRS. Раздел 4 перечисляет принятые решения (подробно — в `adr/`). Раздел 5 — приложения. Изменения вносятся через pull-request с ревью, история изменений ведётся в таблице в начале документа.

---

## 2. Обзор дизайна {#2-design-overview}

Система проектируется как монолитное web-приложение с чёткими внутренними модулями (каталог, бронирование, заказы, QR, почта, администрирование), одной реляционной БД PostgreSQL и фоновой обработкой исходящих писем. Монолит выбран из-за малого размера команды и сроков (см. SRS, REQ-DIST-001); модульность обеспечивает дальнейшее выделение сервисов.

### 2.1 Задачи стейкхолдеров {#21-stakeholder-concerns}

| Стейкхолдер | Основные задачи | Точки зрения |
|-------------|-----------------|--------------|
| Покупатель | Быстрая покупка, отсутствие двойной продажи, получение билета | Context, Interaction, State dynamics |
| Администратор зала | Управление афишей, статистика, отмена броней | Context, Interface, Information |
| Контролёр | Быстрая и надёжная проверка билета | Interface, Interaction |
| Заказчик | Сроки и стоимость, полнота функций | Composition, Resources |
| Разработчик | Понятная структура, возможность тестирования | Composition, Logical, Interface, Patterns |
| Оператор (развёртывание) | Простой запуск и восстановление | Deployment, Resources |

### 2.2 Выбранные точки зрения {#22-selected-viewpoints}

| Точка зрения | Статус | Что адресует | Язык |
|--------------|--------|--------------|------|
| Контекст | Выбрана | Границы системы, акторы | SysML v2 (рисунок Г.1 в SRS) |
| Композиция | Выбрана | Модули и их ответственность | SysML v2, таблица |
| Логическое представление | Выбрана | Основные сущности и сервисы | Таблица классов |
| Физическое представление | Не применяется | Оборудование не проектируется, используется облачный/локальный хост | — |
| Структура | Включена в Композицию | Части и соединения | SysML v2 |
| Зависимости | Выбрана | Порядок реализации и связанность модулей | Таблица |
| Информация | Выбрана | Схема БД | Таблица сущностей |
| Интерфейс | Выбрана | REST API | Таблица методов |
| Взаимодействие | Выбрана | Сценарий покупки и проверки билета | Пошаговое описание |
| Алгоритм | Выбрана | Бронирование места, подпись QR | Псевдокод |
| Динамика состояний | Выбрана | Жизненный цикл места, брони, билета | Таблица переходов |
| Параллелизм | Выбрана | Конкурентные брони одного места | Описание |
| Паттерны | Выбрана | Применённые шаблоны | Таблица |
| Варианты использования (UML) | Выбрана | Требования с точки зрения пользователей | UML use-case (`docs/use-cases.md`) |
| Активность (UML) | Выбрана | Сценарий покупки | UML activity (`docs/uml.md`) |
| Развёртывание | Выбрана | Docker Compose | Таблица узлов |
| Классы (UML) | Выбрана | Типы системы, атрибуты, операции и связи | UML class (`docs/structure.md`) |
| Компоненты (UML) | Выбрана | Модули, интерфейсы и зависимости | UML component (`docs/structure.md`) |
| Развёртывание (UML) | Выбрана | Узлы, артефакты и каналы связи | UML deployment (`docs/structure.md`) |
| Ресурсы | Выбрана | Лимиты и узкие места | Таблица |

---

## 3. Проектные представления {#3-design-views}

### DV-001-context

- **ID**: DV-001-context
- **Title**: Контекст системы
- **Viewpoint**: Контекст
- **Representation**: Система «EasyTicket» взаимодействует с тремя классами актёров — покупателем, администратором и контролёром — через web-интерфейс по HTTPS. Внешние компоненты: PostgreSQL (хранение данных), библиотека qrcode (генерация изображения QR), SMTP-сервер (в разработке — mock SMTP на порту 1025). Диаграмма структуры: `srs/diagrams/G1_system_structure.png`, модель: `srs/model/easyticket.sysml` (`EasyTicketContext`).
- **More Information**: SRS 1.2, 2.1, 2.4; REQ-INT-001…006.

### DV-002-composition

- **ID**: DV-002-composition
- **Title**: Композиция модулей
- **Viewpoint**: Композиция
- **Representation**:

| Модуль | Ответственность | Реализует требования |
|--------|-----------------|----------------------|
| `catalog` | Список и карточка мероприятий, фильтры | REQ-FUNC-001, 002 |
| `reservations` | Схема зала, корзина, временная бронь | REQ-FUNC-003, 004, 005 |
| `orders` | Оформление заказа, эмуляция оплаты, поиск заказа, проверка билета | REQ-FUNC-006, 009, 010 |
| `qr` | Генерация подписанного QR-кода | REQ-FUNC-007, REQ-SEC-002 |
| `mail` | Формирование и отправка писем, повторные попытки | REQ-FUNC-008, REQ-REL-001 |
| `admin` | Вход сотрудников, управление мероприятиями, статистика, отмена броней | REQ-FUNC-011…014 |
| `web` | HTML-шаблоны и клиентский JS схемы зала | REQ-INT-001…006 |
| `core` | Конфигурация, доступ к БД, журналирование | REQ-OBS-001…003 |

- **More Information**: модуль `orders` вызывает `qr` и `mail`; все модули используют `core`. ADR-0001.

### DV-003-logical

- **ID**: DV-003-logical
- **Title**: Логическая модель
- **Viewpoint**: Логическое представление
- **Representation**: Основные сущности: `Event`, `Hall`, `Seat`, `SeatHold` (бронь места), `Order`, `Ticket`, `StaffUser`, `OutboxMessage`. Сервисы: `CatalogService`, `ReservationService`, `OrderService`, `QrService`, `MailService`, `AdminService` (соответствуют частям модели SysML v2). Слой доступа к данным отделён от бизнес-логики интерфейсами репозиториев. Диаграммы классов: DV-017.
- **More Information**: SysML v2: `EasyTicketSystem`, `item def Seat`, `Reservation`, `Order`, `Ticket`.

### DV-004-information

- **ID**: DV-004-information
- **Title**: Модель данных
- **Viewpoint**: Информация
- **Representation**:

| Таблица | Ключевые поля | Связи / ограничения |
|---------|---------------|---------------------|
| `halls` | id, name | — |
| `seats` | id, hall_id, row, number, category | UNIQUE (hall_id, row, number) |
| `events` | id, hall_id, title, genre, starts_at, status | status ∈ {draft, active, ended} |
| `event_prices` | event_id, category, price_byn | PK (event_id, category) |
| `seat_holds` | id, event_id, seat_id, cart_id, expires_at, status | UNIQUE (event_id, seat_id); status ∈ {active, sold}; просроченные брони (`active`, `expires_at` ≤ now) удаляются, поэтому уникальность действует только для действующих броней и проданных мест |
| `orders` | id, order_no, email, event_id, created_at, status | order_no UNIQUE |
| `tickets` | id, order_id, seat_id, qr_payload, used_at, refunded_at | used_at NULL — билет не использован; refunded_at задаётся при возврате |
| `staff_users` | id, login, password_hash, role | role ∈ {admin, controller} |
| `outbox` | id, order_id, to_email, attempts, next_try_at, status | status ∈ {pending, sent, failed} |
| `audit_log` | id, actor, action, entity, created_at | запись отмен броней и входов |

- **More Information**: REQ-FUNC-004…006, 009, 010, 014; ADR-0002, ADR-0004.

### DV-005-interface

- **ID**: DV-005-interface
- **Title**: Внешний REST-интерфейс
- **Viewpoint**: Интерфейс
- **Representation**: Формат JSON, версия `v1`, описание в OpenAPI (Swagger UI). Методы перечислены в SRS 3.1.3: `GET /api/events`, `GET /api/events/{id}/seats`, `POST /api/reservations`, `POST /api/orders`, `POST /api/orders/{id}/pay`, `GET /api/orders/{id}/tickets`, `POST /api/tickets/verify`, `POST /api/admin/login`, `/api/admin/events`, `GET /api/admin/stats`, `DELETE /api/admin/reservations/{id}`. Реализованы в итерации 2: `GET /api/events/{id}/seats` (схема зала со статусами; необязательный `cart_id` помечает свои места), `POST /api/reservations` (`{"event_id": 1, "seat_ids": [10, 11], "cart_id": null}` → 201, корзина и `cart_id`), `GET /api/carts/{cart_id}` (состав, сумма, `seconds_left`), `DELETE /api/carts/{cart_id}/seats/{seat_id}`. Идентификаторы мероприятий и мест — целые числа БД. Ошибки: 400 (неверные данные), 401/403 (доступ), 404, 409 (место занято или бронь истекла), 422.
- **More Information**: REQ-MAINT-002; ADR-0001.

### DV-006-interaction

- **ID**: DV-006-interaction
- **Title**: Сценарий покупки билета
- **Viewpoint**: Взаимодействие
- **Representation**:
  1. Покупатель выбирает места → `POST /api/reservations`; `ReservationService` атомарно создаёт брони, возвращает `expires_at` (+10 мин).
  2. Покупатель вводит email → `POST /api/orders`; `OrderService` проверяет, что бронь действует.
  3. `POST /api/orders/{id}/pay` (эмуляция) → места «Продано», `QrService` создаёт подписанные QR для каждого билета.
  4. `OrderService` записывает письмо в `outbox`; ответ покупателю сразу возвращается с данными билета.
  5. Фоновый обработчик берёт письмо из `outbox` и отправляет на SMTP не позднее 60 с; при ошибке — до 3 повторов с интервалом 1 мин.
  - **Путь отказа:** бронь истекла → 409, места «Свободно»; ошибка SMTP → заказ остаётся оформленным, билет доступен по номеру заказа (REQ-FUNC-009).
- **More Information**: REQ-FUNC-005…008; SysML v2: `PurchaseScenario`; ADR-0004.

### DV-007-algorithm

- **ID**: DV-007-algorithm
- **Title**: Алгоритмы бронирования и подписи QR
- **Viewpoint**: Алгоритм
- **Representation**:
  ```
  add_to_cart(event_id, seat_ids, cart_id):
      проверить: мероприятие активно и не началось; места принадлежат залу мероприятия
      BEGIN
      DELETE FROM seat_holds WHERE status='active' AND expires_at <= now()   -- ленивая очистка
      если в корзине есть места другого мероприятия: ROLLBACK, ошибка 409
      если мест в корзине + новых > 10: ROLLBACK, ошибка 422
      expires_at = expires_at существующей корзины, иначе now()+10min        -- общий срок брони корзины
      for seat in новые места:
          INSERT INTO seat_holds(event_id, seat_id, cart_id, expires_at, status='active')
          -- UNIQUE (event_id, seat_id): второй INSERT того же места даёт нарушение целостности
          -- при нарушении: ROLLBACK (не бронируется ни одно место), вернуть 409
      COMMIT
  sign(payload):    signature = HMAC_SHA256(secret_key, canonical_json(payload))
  verify(qr):       пересчитать подпись; сравнить за постоянное время; проверить tickets.used_at IS NULL;
                    атомарно UPDATE tickets SET used_at=now() WHERE id=? AND used_at IS NULL
  ```
- **More Information**: REQ-FUNC-005, 007, 010, REQ-SEC-002, REQ-SEC-006; ADR-0002, ADR-0003.

### DV-008-state-dynamics

- **ID**: DV-008-state-dynamics
- **Title**: Состояния места и билета
- **Viewpoint**: Динамика состояний
- **Representation**:

| Объект | Из состояния | Событие | В состояние |
|--------|--------------|---------|-------------|
| Место | Свободно | AddToCart | Забронировано |
| Место | Забронировано | ReservationTimeout / RemoveFromCart / AdminCancel | Свободно |
| Место | Забронировано | PaymentConfirmed | Продано |
| Билет | Выдан | ScanValid | Использован |
| Билет | Выдан / Использован | ScanInvalid / повторное сканирование | без изменений (отказ) |
| Билет | Выдан | Refund (не позднее чем за 24 ч до начала) | Возвращён; место → Свободно |

- **More Information**: SysML v2: `SeatLifecycle`, `TicketLifecycle`; REQ-FUNC-003, 005, 010.

### DV-009-concurrency

- **ID**: DV-009-concurrency
- **Title**: Параллельные запросы к одному месту
- **Viewpoint**: Параллелизм
- **Representation**: Защита от двойной продажи выполняется на уровне базы данных: ограничение `UNIQUE (event_id, seat_id)` в `seat_holds`, просроченные брони удаляются перед вставкой, операция бронирования атомарна (транзакция, откат при любом конфликте). Два одновременных запроса на одно место приводят к успешной вставке одной строки и к конфликту для второй (ответ 409). Освобождение просроченных броней выполняется лениво при каждом запросе схемы зала и корзины; функция `release_expired` реализована в итерации 2, её периодический запуск раз в минуту не входил в итерацию 2. Проверка билета использует условное обновление `used_at IS NULL`.
- **More Information**: REQ-FUNC-005, REQ-SEC-006, REQ-REL-003; ADR-0002.

### DV-010-patterns

- **ID**: DV-010-patterns
- **Title**: Применённые паттерны
- **Viewpoint**: Паттерны
- **Representation**:

| Паттерн | Где применяется | Зачем |
|---------|-----------------|-------|
| Layered architecture | Модули: web → сервисы → репозитории → БД | Разделение ответственности |
| Repository | Доступ к данным | Подмена БД в тестах |
| Transactional Outbox | Письма | Надёжная отправка, повторные попытки |
| Dependency Injection | Сервисы API | Тестируемость |
| Signed token | QR-код | Защита от подделки без обращения к БД при чтении |

### DV-011-deployment

- **ID**: DV-011-deployment
- **Title**: Развёртывание
- **Viewpoint**: Развёртывание
- **Representation**: Docker Compose, один узел:

| Контейнер | Назначение | Порт |
|-----------|-----------|------|
| `app` | Web-приложение и REST API, фоновый обработчик писем | 8000 |
| `db` | PostgreSQL | 5432 (внутренний) |
| `smtp` | mock SMTP (например, MailHog) и веб-интерфейс просмотра писем | 1025, 8025 |

  Конфигурация (ключ подписи QR, строка подключения к БД, параметры SMTP) — переменные окружения.
- **More Information**: REQ-INST-001, REQ-PORT-001, REQ-DIST-001. UML-диаграмма развёртывания: DV-019.

### DV-012-resources

- **ID**: DV-012-resources
- **Title**: Ресурсы и ограничения
- **Viewpoint**: Ресурсы
- **Representation**: Узкие места: соединения с БД (пул 10–20), запросы схемы зала (кэшировать статическую часть схемы, динамический статус запрашивать отдельно), генерация QR (≤ 1 с на билет), размер заказа ≤ 10 мест. Целевые показатели: главная страница ≤ 2 с, API ≤ 500 мс (95-й процентиль) при 100 одновременных запросах.
- **More Information**: REQ-PERF-001…004.

### DV-013-use-cases

- **ID**: DV-013-use-cases
- **Title**: Модель вариантов использования
- **Viewpoint**: Варианты использования (UML)
- **Representation**: Диаграмма `uml/usecase.png` (текст — `uml/src/usecase.puml`) с 5 актёрами (покупатель, администратор, контролёр, SMTP-сервер, время) и 13 прецедентами UC-01…UC-13; связи: коммуникация, `include` (UC-04 → UC-05; UC-08, 09, 10, 12 → UC-11), `extend` (UC-07 → UC-06). У каждого актёра и прецедента есть описание, предусловия, потоки событий и постусловия: `docs/use-cases.md`. Термины — `docs/glossary.md`, сквозные требования — `docs/supplementary-spec.md`.
- **More Information**: SRS 2.4, 3.2; ADR-0006.

### DV-014-activity

- **ID**: DV-014-activity
- **Title**: Диаграмма активности «Покупка билета»
- **Viewpoint**: Активность (UML)
- **Representation**: Диаграмма `uml/activity-purchase.png` (текст — `uml/src/activity-purchase.mmd`): выбор места и бронь, ввод email, эмуляция оплаты, создание заказа и билетов, фоновая отправка письма с повторами. Ветвления: место свободно, лимит 10 мест, email корректен, бронь действует, результат отправки письма.
- **More Information**: UC-03, UC-04, UC-05; REQ-FUNC-004…008, REQ-REL-001; ADR-0002, ADR-0004, ADR-0006.

### DV-015-state-machines

- **ID**: DV-015-state-machines
- **Title**: Диаграммы состояний места и билета
- **Viewpoint**: Динамика состояний (UML)
- **Representation**: Диаграммы `uml/state-seat.png` и `uml/state-ticket.png`. Место: Free → Reserved → Sold, возврат в Free по таймауту, удалению из корзины, отмене администратором и возврату билета. Билет: Issued → Used или Refunded; повторное сканирование и сканирование недействительного билета отклоняются.
- **More Information**: DV-008, UC-03, UC-07, UC-08, UC-12, UC-13; REQ-FUNC-003, 005, 010, 015.

### DV-016-sequence

- **ID**: DV-016-sequence
- **Title**: Диаграммы последовательности покупки и проверки билета
- **Viewpoint**: Взаимодействие (UML)
- **Representation**: Диаграммы `uml/sequence-purchase.png` (покупатель, WebUI, RestApi, ReservationService, OrderService, QrService, OutboxWorker, SMTP; фрагмент `alt` для истёкшей брони) и `uml/sequence-verify.png` (контролёр, WebUI, RestApi, OrderService, PostgreSQL; условное обновление `used_at IS NULL`). Сообщения соответствуют методам REST API (SRS 3.1.3).
- **More Information**: DV-006, DV-007, DV-009; UC-03…UC-05, UC-08; REQ-FUNC-005…008, 010.

### DV-017-class-diagrams

- **ID**: DV-017-class-diagrams
- **Title**: Диаграммы классов
- **Viewpoint**: Классы (UML)
- **Representation**: Две диаграммы (`uml/class-domain.png`, `uml/class-services.png`; текст Mermaid — `uml/src/class-domain.mmd`, `uml/src/class-services.mmd`). Предметная область: `Hall`, `Seat`, `Event`, `EventPrice`, `SeatHold`, `Order`, `Ticket`, `OutboxMessage`, `StaffUser` с наследниками `Administrator` и `Controller`, перечисления `EventStatus`, `HoldStatus`, `TicketState`; связи: композиция (`Hall`–`Seat`, `Order`–`Ticket`), ассоциации с кратностью, агрегация (`Order`–`OutboxMessage`), обобщение. Сервисный слой: `RestApi`, `WebRenderer`, `CatalogService`, `ReservationService`, `AuthService`, `Database`, `Settings`, иерархии исключений `ReservationError` и `AuthError`, интерфейс `EmailSender` и его реализация `SmtpEmailSender` (итерация 3), планируемые `OrderService`, `QrService`, `MailService`. Операции сервисов получены из сообщений диаграмм последовательности (DV-016).
- **More Information**: DV-003, DV-004, DV-010; `docs/structure.md`, разделы 1–2; ADR-0007; REQ-FUNC-001…005, 011.

### DV-018-component-diagram

- **ID**: DV-018-component-diagram
- **Title**: Диаграмма компонентов
- **Viewpoint**: Компоненты (UML)
- **Representation**: Диаграмма `uml/component.png` (текст — `uml/src/component.puml`). Подсистема «EasyTicket» содержит компоненты `web`, `RestApi`, `catalog`, `reservations`, `auth`, `core` (реализованы) и `orders`, `qr`, `mail` (итерация 3). Предоставляемые интерфейсы: `IPages`, `IRest`, `ICatalog`, `IReservations`, `IAuth`, `IStorage` (и планируемые `IOrders`, `IQr`, `IMail`); внешние компоненты: PostgreSQL (`ISql`), библиотека `qrcode` (`IQrLib`), mock SMTP (`ISmtp`). Зависимости направлены сверху вниз: браузер → `RestApi` → сервисы → `core` → БД.
- **More Information**: DV-002, DV-010; `docs/structure.md`, раздел 3; ADR-0001, ADR-0007; REQ-INT-001…006, REQ-MAINT-002.

### DV-019-deployment-diagram

- **ID**: DV-019-deployment-diagram
- **Title**: Диаграмма развёртывания (UML)
- **Viewpoint**: Развёртывание (UML)
- **Representation**: Диаграмма `uml/deployment.png` (текст — `uml/src/deployment.puml`): устройство пользователя с браузером; хост Docker Compose с узлами-контейнерами `app` (python:3.12-slim, порт 8000; артефакты — пакет `src/easyticket/`, `requirements.txt`; манифестация компонента «EasyTicket»), `db` (postgres:16, порт 5432) и `smtp` (mailhog/mailhog, порты 1025 и 8025). Линии связи: HTTP 8000 (браузер — `app`), TCP 5432 (`app` — `db`), SMTP 1025 (`app` — `smtp`), HTTP 8025 (просмотр писем, только разработка). Конфигурация передаётся переменными окружения.
- **More Information**: DV-011; `docs/structure.md`, раздел 4; `docker-compose.yml`, `Dockerfile`; ADR-0007; REQ-INST-001, REQ-PORT-001, REQ-DIST-001.

---

## 4. Решения {#4-decisions}

| ID | Решение | Статус | Файл |
|----|---------|--------|------|
| ADR-0001 | Backend на Python с фреймворком FastAPI | proposed | `adr/0001-backend-framework.md` |
| ADR-0002 | Защита от двойной брони средствами PostgreSQL | proposed | `adr/0002-double-booking-prevention.md` |
| ADR-0003 | QR-код с подписью HMAC-SHA256 и проверкой в БД | proposed | `adr/0003-qr-code-signing.md` |
| ADR-0004 | Отправка писем через таблицу outbox с повторами | proposed | `adr/0004-email-delivery.md` |
| ADR-0005 | Серверные шаблоны с лёгким JS для схемы зала | proposed | `adr/0005-web-ui-approach.md` |
| ADR-0006 | Моделирование динамического поведения на UML в текстовом виде | proposed | `adr/0006-uml-modeling.md` |
| ADR-0007 | Моделирование статической структуры на UML: классы, компоненты, развёртывание | proposed | `adr/0007-static-structure-modeling.md` |

---

## 5. Приложения {#5-appendixes}

- Приложение А. План реализации по итерациям и приоритеты: `sdd/plan.md`.
- Приложение Б. Матрица трассировки «требование → представление дизайна → итерация»:

| Требование | Представления | Итерация (план v3) |
|------------|---------------|--------------------|
| REQ-FUNC-001, 002 | DV-002, 005 | 1 |
| REQ-FUNC-011 | DV-002, 005 | 1 |
| REQ-FUNC-003, 004, 005 | DV-004, 006, 007, 008, 009 | 2 |
| REQ-FUNC-006, 007, 008, 010 | DV-006, 007, 008, 010 | 3 |
| REQ-FUNC-009, 014 | DV-004, 005 | 3 |
| REQ-FUNC-012, 015 | DV-004, 005, 008 | 4 |
| REQ-FUNC-013 | DV-004, 005 | 5 |
| REQ-PERF, REQ-SEC, REQ-REL (проверка) | DV-009, 012 | 5 |
| Структура: классы, компоненты, развёртывание (UML) | DV-017, 018, 019 | ЛР6 |

Итерации указаны по плану версии 3 (`sdd/plan.md`, раздел 6).
