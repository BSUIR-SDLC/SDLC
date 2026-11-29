# DoneDeal — диаграммы статической структуры

Диаграммы построены на основе модели данных и архитектуры из `sdd/sdd.md`, глоссария (`docs/glossary.md`) и диаграмм динамического поведения (`docs/uml/dynamic-diagrams.md`). Исходные коды лежат в `docs/uml/src/` (Graphviz DOT).

## 1. Диаграммы классов

### Формат описания

- Атрибут: `видимость имя: тип` (например, `-budget: Money`). Видимость: `+` public, `-` private, `#` protected, `~` package.
- Операция: `видимость имя(параметр: тип, ...): тип_результата` (например, `+payout(taskId: int, key: String): Payment`).
- На диаграммах типы параметров в сигнатурах опущены для компактности (UML это допускает); типы атрибутов и результатов указаны.
- Абстрактный класс показан курсивом, интерфейс и перечисление — со стереотипами `«interface»` и `«enumeration»`.

### 1.1 Пользователи и задачи

Исходный код: `src/class_users_tasks.dot`.

![Классы: пользователи и задачи](img/class_users_tasks.png)

### 1.2 Платежи, отзывы и споры

Исходный код: `src/class_payments.dot`.

![Классы: платежи, отзывы, споры](img/class_payments.png)

### 1.3 Сервисный слой и интеграции

Исходный код: `src/class_services.dot`.

![Классы: сервисы и интеграции](img/class_services.png)

### Связи между классами

| Связь | Пример | Почему выбрана |
|---|---|---|
| Обобщение | `User` → `Customer`, `Performer`, `Administrator` | У ролей общие данные входа, но разное поведение |
| Ассоциация | `Customer` — `Task` (1 : 0..*), `Task` — `Payment` (1 : 0..1) | Объекты связаны, но живут независимо |
| Агрегация | `Task` ◇— `Application` | Отклик — самостоятельная сущность со своим статусом, он может существовать и после выбора другого кандидата |
| Композиция | `Task` ◆— `Attachment` | Вложение не существует без задачи и удаляется вместе с ней |
| Зависимость | `Task` ┈> `TaskStatus`, `TaskService` ┈> `PaymentService` (`«use»`) | Один класс использует другой, но не хранит ссылку |
| Реализация | `TestPaymentGateway` ┈▷ `PaymentGateway` | Класс реализует интерфейс; сервис зависит от интерфейса, а не от реализации |

## 2. Диаграмма компонентов

Исходный код: `src/component.dot`.

![Диаграмма компонентов](img/component.png)

| Компонент | Предоставляет | Требует |
|---|---|---|
| WebClient | — | IRestApi |
| ApiLayer | IRestApi | IAuth, ITasks, IApplications, IReviews, IDisputes |
| Auth | IAuth | — |
| Tasks | ITasks | IPayments, INotifications |
| Applications | IApplications | ITasks, INotifications |
| Reviews | IReviews | ITasks |
| Disputes | IDisputes | IPayments, INotifications |
| Payments | IPayments | IGateway |
| Notifications | INotifications | IEmail |
| PaymentGateway (внешний) | IGateway | — |
| EmailService (внешний) | IEmail | — |

Предоставляемый интерфейс показан кружком, требуемый — пунктирной стрелкой зависимости к кружку. Доступ к базе данных осуществляется через интерфейсы репозиториев (диаграмма 1.3) и показан на диаграмме развёртывания.

## 3. Диаграмма развёртывания

Исходный код: `src/deployment.dot`.

![Диаграмма развёртывания](img/deployment.png)

| Узел | Среда выполнения | Артефакт |
|---|---|---|
| Компьютер пользователя («device») | Веб-браузер | `bundle.js` (React SPA) |
| Сервер приложения («device») | Nginx | `static/` (сборка SPA) |
| | Node.js 20 | `donedeal-api` (`dist/`) |
| Сервер базы данных («device») | PostgreSQL 16 | `donedeal.sql` (схема и данные) |
| Платёжный шлюз («device», внешний) | — | — |
| Почтовый сервис («device», внешний) | — | — |

| Канал связи | Протокол |
|---|---|
| Браузер — Nginx | HTTPS |
| Nginx — Node.js | HTTP (localhost), REST / JSON |
| Node.js — PostgreSQL | TCP 5432 (SQL) |
| Node.js — платёжный шлюз | HTTPS (REST), ответы — webhook по HTTPS |
| Node.js — почтовый сервис | SMTP или HTTPS API |

Связь `«manifest»`: артефакт `bundle.js` реализует компонент WebClient, артефакт `donedeal-api` — подсистему DoneDeal Server (ApiLayer и модули).
