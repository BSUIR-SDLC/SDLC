# RepuTrust — Описание проектирования ПО (SDD)

Версия 0.1 · 06.11.2026 · Автор: Ермалович М.С.

## 1. Введение

### 1.1 Назначение
Документ описывает архитектуру и проектные решения модуля RepuTrust на основе согласованных бизнес-требований ([srs/RepuTrust-vision-scope.md](../srs/RepuTrust-vision-scope.md), pull-request #42) и системных требований ([docs/system-requirements.md](../docs/system-requirements.md)).

### 1.2 Область применения
Модуль репутации для онлайн-платформы услуг: отзывы, рейтинг, API рейтинга, споры, уведомления.

### 1.3 Ссылки
- Бизнес-требования (BG-1…BG-4, F-1…F-6, R-1…R-5), системные требования, план проекта (`docs/project-plan.md`).
- Протоколы архитектурных решений: `adr/0001…0004`.

## 2. Обзор системы

RepuTrust — отдельный сервис, взаимодействующий с платформой по HTTP. Платформа выступает источником пользователей, ролей и фактов завершённых сделок и выполняет аутентификацию. Модули платформы получают рейтинг через REST API. Уведомления отправляются через SMTP-сервер.

## 3. Архитектурное проектирование

Стиль: модульный монолит (ADR-0001). Диаграмма:

![Архитектура](img/architecture.png)

| Компонент | Ответственность |
|---|---|
| Web UI и REST API | Приём HTTP-запросов, проверка ключа API и ролей, отображение страниц профиля, формы спора и панели модератора |
| Review Service | Приём и проверка отзывов, история версий |
| Rating Calculator | Расчёт и пересчёт рейтинга по среднему взвешенному (ADR-0003) |
| Dispute Service | Создание споров, статусы, решения модератора |
| Platform Adapter | Получение пользователей, ролей и завершённых сделок от платформы |
| Notification Service | Формирование и отправка e-mail-уведомлений |
| Слой доступа к данным | Репозитории для работы с PostgreSQL (ADR-0002) |

## 4. Проектирование данных

| Таблица | Основные поля |
|---|---|
| reviews | id, deal_id, author_id, target_id, score (1–5), text, status (active / hidden), created_at; уникальность (deal_id, author_id) |
| review_versions | id, review_id, score, text, status, changed_by, changed_at |
| ratings | user_id (PK), rating, reviews_count, updated_at |
| disputes | id, review_id, opened_by, reason (ложная информация / оскорбление / отзыв не по сделке / нарушение правил платформы / другое), description, status, opened_at, due_at |
| dispute_evidence | id, dispute_id, file_name, storage_path |
| dispute_decisions | id, dispute_id, moderator_id, decision, justification, decided_at |
| notifications | id, user_id, type, payload, status, created_at, sent_at |
| api_keys | id, name, key_hash, active |

Статусы спора: `Открыт` → `На рассмотрении` → `Решён` или `Отклонён`. Один активный спор на отзыв обеспечивается ограничением в базе данных.

## 5. Проектирование компонентов

### 5.1 Rating Calculator
Компонент не зависит от веб-слоя и базы данных (SYS-013). Интерфейс:

```cpp
struct ReviewScore {
    int score;
    int ageDays;
};

class RatingCalculator {
public:
    std::optional<double> calculate(const std::vector<ReviewScore>& reviews) const;
};
```

Вес отзыва: `w = 0.5^(ageDays / 180)`, рейтинг — `Σ(w·score) / Σw`. Для пустого списка (исполнитель без отзывов) возвращается пустое значение: рейтинг не определён, API возвращает `rating = null`, профиль показывает «Нет отзывов». Пример: отзывы (5, 0 дней), (4, 180 дней), (1, 360 дней) дают 4,14.

### 5.2 Пересчёт рейтинга
После добавления отзыва и после решения по спору рейтинг пересчитывается и записывается в таблицу `ratings`; API читает готовое значение (ADR-0003).

### 5.3 Рассмотрение спора
Dispute Service проверяет роль модератора, требует непустое обоснование, пишет решение в `dispute_decisions` и журнал. Решение «скрыть отзыв» создаёт запись в `review_versions`, меняет статус отзыва на `hidden` и запускает пересчёт рейтинга.

## 6. Интерфейсы

| Метод и путь | Назначение | Доступ |
|---|---|---|
| POST /api/v1/reviews | Создать отзыв | Участник сделки |
| GET /api/v1/users/{id}/reviews | История отзывов | Любой пользователь |
| GET /api/v1/users/{id}/rating | Рейтинг пользователя | Модули платформы (ключ API) |
| POST /api/v1/disputes | Открыть спор | Автор или адресат отзыва |
| GET /api/v1/disputes?status= | Список споров | Модератор |
| POST /api/v1/disputes/{id}/decision | Решение по спору | Модератор |

## 7. Прослеживаемость

| Системное требование | Компонент |
|---|---|
| SYS-002 | Platform Adapter |
| SYS-003, SYS-007 | Review Service |
| SYS-004 | Rating Calculator |
| SYS-005, SYS-006, SYS-008 | Web UI и REST API |
| SYS-009, SYS-010 | Dispute Service |
| SYS-014 | Notification Service |
| SYS-001, SYS-017 | Слой доступа к данным |

## 8. Архитектурные решения
ADR-0001 (модульный монолит), ADR-0002 (PostgreSQL), ADR-0003 (кэшированный рейтинг), ADR-0004 (C++17 и REST-фреймворк).
