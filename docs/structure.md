# UML-модели статической структуры EasyTicket

Версия 0.1. Подготовил: Питковский В.В. Дата: 27.11.2026. Диаграммы классов описаны текстом (Mermaid) и отображаются на GitHub, диаграммы компонентов и развёртывания описаны в PlantUML (`uml/src/*.puml`), растровые копии лежат в `uml/*.png`. Выбор способа записи и механизмы построения диаграмм и связи между ними — в `adr/0007-static-structure-modeling.md`.

Порядок построения: диаграммы последовательности (`docs/uml.md`) → **диаграммы классов** → **диаграмма компонентов** → **диаграмма развёртывания**. Классы получают операции из сообщений диаграмм последовательности, компоненты объединяют классы и предоставляют их операции через интерфейсы, артефакты развёртывания воплощают компоненты на узлах. Основание: SRS (`srs/srs.md`), SDD (`sdd/sdd.md`, DV-002, DV-003, DV-004, DV-011), код итераций 1–2 (`src/easyticket/`).

## 1. Диаграмма классов: предметная область

Сущности соответствуют таблицам БД (SDD DV-004). `StaffUser` с наследниками `Administrator` и `Controller` — модель ролей (в БД роль хранится полем `role`). Классы `Order`, `Ticket`, `OutboxMessage` будут реализованы в итерации 3. Кратность: `Seat` входит в один `Hall` (композиция), `Order` содержит от 1 до 10 `Ticket` (композиция), `SeatHold` связывает мероприятие и место (ограничение `UNIQUE (event_id, seat_id)` исключает двойную бронь, ADR-0002).

![Диаграмма классов: предметная область](../uml/class-domain.png)

```mermaid
classDiagram
    direction LR
    class Hall {
        -id: Integer
        -name: String
    }
    class Seat {
        -id: Integer
        -rowLabel: String
        -number: Integer
        -category: String
    }
    class Event {
        -id: Integer
        -title: String
        -genre: String
        -description: String
        -venue: String
        -startsAt: DateTime
        -status: EventStatus
    }
    class EventPrice {
        -category: String
        -priceByn: Decimal
    }
    class SeatHold {
        -id: Integer
        -cartId: String
        -expiresAt: DateTime
        -status: HoldStatus
        +isExpired(now: DateTime) Boolean
    }
    class Order {
        -id: Integer
        -orderNo: String
        -email: String
        -createdAt: DateTime
        -status: String
    }
    class Ticket {
        -id: Integer
        -qrPayload: String
        -usedAt: DateTime
        -refundedAt: DateTime
        +state() TicketState
    }
    class OutboxMessage {
        -id: Integer
        -toEmail: String
        -attempts: Integer
        -nextTryAt: DateTime
        -status: String
    }
    class StaffUser {
        -id: Integer
        -login: String
        -passwordHash: String
        -failedAttempts: Integer
        -lockedUntil: DateTime
        +verifyPassword(password: String) Boolean
    }
    class Administrator {
        +manageEvents() void
        +cancelHold(holdId: Integer) void
    }
    class Controller {
        +verifyTicket(payload: String) Boolean
    }
    class EventStatus {
        <<enumeration>>
        draft
        active
        ended
    }
    class HoldStatus {
        <<enumeration>>
        active
        sold
    }
    class TicketState {
        <<enumeration>>
        issued
        used
        refunded
    }

    Hall "1" *-- "1..*" Seat : состоит из
    Event "1" *-- "1..*" EventPrice : цены по категориям
    Event "0..*" --> "1" Hall : проходит в
    SeatHold "0..*" --> "1" Event : для мероприятия
    SeatHold "0..1" --> "1" Seat : закрепляет
    Order "0..*" --> "1" Event : на мероприятие
    Order "1" *-- "1..10" Ticket : содержит
    Ticket "0..1" --> "1" Seat : место
    Order "1" o-- "0..*" OutboxMessage : уведомления
    StaffUser <|-- Administrator
    StaffUser <|-- Controller
    Event ..> EventStatus
    SeatHold ..> HoldStatus
    Ticket ..> TicketState
```

## 2. Диаграмма классов: сервисный слой и инфраструктура

Модули `catalog`, `reservations`, `auth` реализованы как наборы функций; на диаграмме они показаны классами-сервисами (стереотип модуля не используется), потому что SDD DV-003 описывает их как сервисы. Исключения образуют иерархию обобщения; `EmailSender` — интерфейс с реализацией `SmtpEmailSender` (запланирована на итерацию 3), заглушка для тестов реализует тот же интерфейс (полиморфизм, ADR-0004). Элементы со стереотипом `planned` в коде пока отсутствуют.

![Диаграмма классов: сервисный слой](../uml/class-services.png)

```mermaid
classDiagram
    direction LR
    class RestApi {
        -settings: Settings
        -db: Database
        +api_events() Page
        +api_seats(eventId, cartId) SeatMap
        +api_reserve(body) Cart
        +api_cart(cartId) Cart
        +api_cart_remove(cartId, seatId) Cart
        +api_login(body) Token
    }
    class WebRenderer {
        +render_catalog(result, genres, query) String
        +render_event(event, seatMap) String
    }
    class CatalogService {
        +list_events(db, flt, now) Dict
        +list_genres(db) List
        +get_event(db, eventId) Dict
    }
    class EventFilter {
        +dateFrom: String
        +dateTo: String
        +genre: String
        +priceMin: Float
        +priceMax: Float
        +page: Integer
        +pageSize: Integer
    }
    class ReservationService {
        +MAX_SEATS: Integer = 10
        +HOLD_MINUTES: Integer = 10
        +seat_map(db, eventId, now, cartId) Dict
        +add_to_cart(db, eventId, seatIds, cartId, now) Dict
        +remove_from_cart(db, cartId, seatId, now) Dict
        +get_cart(db, cartId, now) Dict
        +release_expired(db, now) Integer
        +new_cart_id()$ String
    }
    class ReservationError {
        +httpStatus: Integer
    }
    class EventNotAvailable
    class SeatUnavailable
    class CartLimitExceeded
    class InvalidSeat
    class CartConflict
    class AuthService {
        +login(db, login, password, secret, now) Dict
        +create_staff(db, login, password, role) Integer
        +verify_token(token, secret, now) Dict
        +hash_password(password: String) String
    }
    class AuthError
    class LockedError {
        +until: DateTime
    }
    class OrderService {
        <<planned, iteration 3>>
        +createOrder(cartId, email) Order
        +verify(qrPayload: String) Boolean
    }
    class QrService {
        <<planned, iteration 3>>
        +generate(ticket: Ticket) Bytes
    }
    class MailService {
        <<planned, iteration 3>>
        +enqueue(order: Order) void
    }
    class EmailSender {
        <<interface>>
        +send(to, subject, body) void
    }
    class SmtpEmailSender {
        <<planned, iteration 3>>
        -host: String
        -port: Integer
        +send(to, subject, body) void
    }
    class Database {
        +url: String
        +dialect: String
        +integrity_error: Type
        +transaction() ContextManager
        +execute(sql, params) Cursor
        +insert(sql, params) Integer
        +fetchall(sql, params) List
        +fetchone(sql, params) Dict
        +init_schema() void
        +close() void
    }
    class Settings {
        +databaseUrl: String
        +secretKey: String
        +sessionTtlSeconds: Integer
        +maxFailedLogins: Integer
        +lockoutMinutes: Integer
        +require_secret() String
    }

    RestApi o-- Database : использует
    RestApi o-- Settings
    RestApi ..> CatalogService : use
    RestApi ..> ReservationService : use
    RestApi ..> AuthService : use
    RestApi ..> WebRenderer : use
    CatalogService ..> EventFilter : use
    CatalogService ..> Database : use
    ReservationService ..> Database : use
    AuthService ..> Database : use
    ReservationError <|-- EventNotAvailable
    ReservationError <|-- SeatUnavailable
    ReservationError <|-- CartLimitExceeded
    ReservationError <|-- InvalidSeat
    ReservationError <|-- CartConflict
    ReservationService ..> ReservationError : throws
    AuthError <|-- LockedError
    AuthService ..> AuthError : throws
    OrderService ..> ReservationService : use
    OrderService ..> QrService : use
    OrderService ..> MailService : use
    MailService ..> EmailSender : use
    EmailSender <|.. SmtpEmailSender
```

### 2.1 Обозначения связей

| Связь | Обозначение Mermaid | Смысл | Пример |
|-------|---------------------|-------|--------|
| Ассоциация | `A "1" --> "0..*" B` | A знает о B, соответствует внешнему ключу; указана кратность | `SeatHold --> Event` |
| Композиция | `A *-- B` | B — неотъемлемая часть A и удаляется вместе с ним | `Order *-- Ticket` |
| Агрегация | `A o-- B` | A использует разделяемый B, который живёт отдельно | `RestApi o-- Database` |
| Обобщение | `A <|-- B` | B наследует A | `StaffUser <|-- Administrator` |
| Реализация | `A <|.. B` | B реализует интерфейс A | `EmailSender <|.. SmtpEmailSender` |
| Зависимость | `A ..> B` | A использует B в операциях, не храня его | `ReservationService ..> Database` |

Формат атрибута: `видимость имя: тип = значение`; формат операции: `видимость имя(параметры) тип`; видимость `+` public, `-` private, `#` protected, `~` package.

## 3. Диаграмма компонентов

Компоненты соответствуют модулям SDD DV-002. Публичные функции модуля образуют предоставляемый интерфейс; запланированные на итерацию 3 компоненты `orders`, `qr`, `mail` показаны пунктиром. Внешние элементы (серый фон): PostgreSQL (в тестах и разработке вместо него SQLite), библиотека `qrcode`, mock SMTP.

![Диаграмма компонентов](../uml/component.png)

Текстовое описание (PlantUML): `uml/src/component.puml`. Растровая копия построена `uml/build_structure.py`.

| Компонент | Файлы | Предоставляет | Требует | Требования |
|-----------|-------|---------------|---------|------------|
| `web` | `web.py`, `templates/` | `IPages` (HTML-страницы) | — | REQ-INT-001…006, REQ-SEC-004 |
| `RestApi` | `main.py` | `IRest` (JSON/REST) | `ICatalog`, `IReservations`, `IAuth`, `IPages`, (`IOrders`) | REQ-MAINT-002 |
| `catalog` | `catalog.py` | `ICatalog`: `list_events`, `list_genres`, `get_event` | `IStorage` | REQ-FUNC-001, 002 |
| `reservations` | `reservations.py` | `IReservations`: `seat_map`, `add_to_cart`, `remove_from_cart`, `get_cart`, `release_expired` | `IStorage` | REQ-FUNC-003, 004, 005 |
| `auth` | `auth.py` | `IAuth`: `login`, `create_staff`, `verify_token` | `IStorage` | REQ-FUNC-011, REQ-SEC-003 |
| `core` | `db.py`, `config.py`, `schema.sql` | `IStorage`: `Database`, `Settings` | `ISql` | REQ-INST-001 |
| `orders` (план) | — | `IOrders`: `createOrder`, `verify` | `IReservations`, `IQr`, `IMail`, `IStorage` | REQ-FUNC-006, 010 |
| `qr` (план) | — | `IQr`: `generate` | `IQrLib` | REQ-FUNC-007 |
| `mail` (план) | — | `IMail`: `enqueue` | `ISmtp`, `IStorage` | REQ-FUNC-008 |

## 4. Диаграмма развёртывания

Развёртывание описано в `docker-compose.yml` и `Dockerfile`: три контейнера на одном хосте. Фоновый обработчик писем (итерация 3) выполняется в контейнере `app`.

![Диаграмма развёртывания](../uml/deployment.png)

Текстовое описание (PlantUML): `uml/src/deployment.puml`.

| Узел | Тип | Артефакты | Порты / связь |
|------|-----|-----------|---------------|
| Устройство пользователя | device | браузер с `event.html` и скриптом схемы зала | HTTP 8000 к `app` |
| Хост Docker Compose | device | контейнеры `app`, `db`, `smtp` | — |
| `app` | execution environment (python:3.12-slim) | пакет `src/easyticket/`, `requirements.txt` | 8000; к `db` TCP 5432; к `smtp` SMTP 1025 |
| `db` | execution environment (postgres:16) | база `easyticket` | 5432 (внутренний) |
| `smtp` | execution environment (mailhog/mailhog) | MailHog | 1025 (SMTP), 8025 (веб-просмотр писем) |

Параметры: `SECRET_KEY`, `ADMIN_PASSWORD`, `DATABASE_URL` — переменные окружения, в репозитории не хранятся.

## 5. Трассировка

| Диаграмма | Прецеденты | Требования | Представление SDD |
|-----------|-----------|------------|-------------------|
| Классы: предметная область | UC-02…UC-08, UC-11, UC-12 | REQ-FUNC-003…008, 010, 011, 015 | DV-017, DV-003, DV-004 |
| Классы: сервисный слой | UC-01…UC-03, UC-11, UC-13 | REQ-FUNC-001…005, 011 | DV-017, DV-002, DV-010 |
| Компоненты | все | REQ-INT, REQ-MAINT, REQ-SEC | DV-018, DV-002 |
| Развёртывание | — | REQ-INST-001, REQ-PORT-001, REQ-DIST-001 | DV-019, DV-011 |
