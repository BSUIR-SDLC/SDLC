# Описание дизайна программного обеспечения

Для TuneBox - Менеджер плейлистов

Версия 0.1

Подготовил: Команда разработки TuneBox

Беларусь, учебный проект

Дата изменения: 2026-12-01

## История изменений

| Name | Date | Reason For Changes | Version |
|------|------|--------------------|---------|
| TuneBox Team | 2026-12-01 | Первоначальное описание проектного дизайна | 0.1 |

## 1. Введение

### 1.1 Назначение документа

Настоящий документ описывает архитектуру и проектное решение десктопного приложения TuneBox версии 0.1. Он предназначен разработчикам, архитектору, тестировщикам и сопровождающему персоналу. По документу можно определить границы системы, основные компоненты, модели данных, интерфейсы, сценарии взаимодействия и решения для реализации требований SRS.

Связанный документ: [srs-template.md](../srs/srs-template.md).

### 1.2 Область применения

TuneBox — локальное десктопное Java-приложение для систематизации музыкальных коллекций, создания пользовательских плейлистов, управления метаданными треков, поиска и фильтрации. Приложение должно сохранять данные между запусками, использовать темный интерфейс и экспортировать выбранный плейлист во внешний M3U-файл.

В область применения входят FR-1–FR-4 и NFR-1–NFR-2. Приложение не воспроизводит аудиофайлы, не синхронизирует коллекцию через сеть и не предоставляет серверные или многопользовательские функции.

### 1.3 Определения, акронимы и сокращения

| Term | Definition |
|------|------------|
| ADR | Architecture Decision Record - документ значимого архитектурного решения |
| FR | Functional Requirement - функциональное требование |
| JDBC | Java Database Connectivity - API Java для доступа к базам данных |
| M3U | Текстовый формат списка воспроизведения |
| MVC | Model-View-Controller - архитектурный шаблон разделения данных, представления и управления |
| NFR | Non-functional Requirement - нефункциональное требование |
| SRS | Software Requirements Specification - спецификация требований к ПО |
| TableModel | Модель Swing, связывающая табличное представление с набором данных |
| UI | User Interface - пользовательский интерфейс |

### 1.4 Ссылки

| Название | Владелец | Версия | Расположение | Тип |
|----------|----------|--------|--------------|-----|
| SRS TuneBox | Команда TuneBox | 0.1 | [srs-template.md](../srs/srs-template.md) | Нормативная |
| ADR хранилища | Команда TuneBox | 0.1 | [0001-local-persistence-for-tunebox.md](../adr/0001-local-persistence-for-tunebox.md) | Нормативная |
| ADR MVC и Swing | Команда TuneBox | 0.1 | [0002-mvc-with-java-swing-for-desktop-ui.md](../adr/0002-mvc-with-java-swing-for-desktop-ui.md) | Нормативная |
| ADR формата экспорта | Команда TuneBox | 0.1 | [0003-m3u-export-format-for-playlists.md](../adr/0003-m3u-export-format-for-playlists.md) | Нормативная |
| IEEE 1016-2009 | IEEE | 2009 | Внешний справочный стандарт | Справочная |

### 1.5 Обзор документа

Раздел 2 определяет стейкхолдеров и выбранные точки зрения. Раздел 3 содержит проектные представления с уровнями детализации для реализации: контекст, компоненты, классы, данные, интерфейсы, сценарии, алгоритмы и развёртывание. Раздел 4 суммирует ссылки на принятые архитектурные решения. Раздел 5 содержит словарь модели данных и матрицу трассируемости.

## 2. Обзор дизайна

TuneBox строится как локальное Java-приложение по шаблону MVC. UI реализуется на Swing, доменная логика отделена от представления, а постоянное хранение реализуется через SQLite с JDBC-драйвером. Данные передаются от базы через репозитории в модель и далее в контроллеры и представления.

### 2.1 Задачи стейкхолдеров

| Стейкхолдер | Основная задача | Адресующие представления |
|-------------|-----------------|--------------------------|
| Пользователь | Быстро управлять плейлистами, находить треки и экспортировать списки | Context, Interface, Interaction |
| Разработчик | Понимать границы модулей и контактные точки для реализации | Composition, Logical, Dependency |
| Тестировщик | Проверять FR/NFR и сценарии отказа | Algorithm, Information, Interaction |
| Сопровождающий | Управлять локальным хранилищем и обновлять приложение | Deployment, Resources, Information |

### 2.2 Выбранные точки зрения

Для проекта выбраны 10 точек зрения: Context, Composition, Logical, Information, Interface, Interaction, Algorithm, State Dynamics, Patterns и Deployment. Physical и Concurrency описываются кратко в Deployment и Resources, поскольку приложение однопроцессное и не использует распределенную среду.

#### 2.2.1 Контекст

Точка зрения определяет TuneBox как черный ящик и показывает пользователя, локальную файловую систему, локальную SQLite-базу и аудиофайлы как входы или результаты работы.

#### 2.2.2 Композиция

Композиция разделяет приложение на UI, Controller, Domain, Repository и Exporter. Внешняя интеграция ограничена JDBC-драйвером SQLite и файловой системой для M3U-файлов.

#### 2.2.3 Логическое представление

Логическое представление описывает классы Playlist, Track, TrackMetadata, PlaylistController, TrackController, Repository-интерфейсы и сервис экспорта.

#### 2.2.4 Физическое представление

TuneBox является однопроцессным desktop-приложением Java на рабочей станции пользователя. Для релиза требуется JRE без отдельного сервера базы данных.

#### 2.2.5 Структура

Структура UI разделена на MainFrame, PlaylistPanel, TrackTable и ExportDialog. Контроллеры получают команды и передают изменения модели или репозиторию.

#### 2.2.6 Зависимости

UI зависит от Controller; Controller зависит от Domain и Repository-интерфейсов; SQLiteRepository реализует эти интерфейсы. ExportService зависит от Domain-моделей и файлового API Java.

#### 2.2.7 Информация

Данные хранятся в SQLite: сущности Playlist, Track и связующая таблица PlaylistTrack. Схема обеспечивает целостность идентификаторов и порядок треков в плейлисте.

#### 2.2.8 Интерфейс

Основные контракты сформированы как Java-интерфейсы Playlists, Tracks и Exporter. Их методы возвращают результат операции или понятную ошибку.

#### 2.2.9 Взаимодействие

Устанавливаются последовательности для создания плейлиста, поиска треков, удаления трека и экспорта M3U. Для операций изменения UI обновляется только после успешного подтверждения модели и репозитория.

#### 2.2.10 Алгоритм

Алгоритм поиска объединяет SQL-фильтрацию по подстроке названия или исполнителя и фильтрацию по жанру. Алгоритм экспорта итеративно записывает треки в порядке position и использует UTF-8.

#### 2.2.11 Динамика состояний

Состояния сущности плейлиста: Draft, Active и Deleted. Состояние UI: NoSelection, PlaylistSelected и Filtering. Удаление доступно только при выбранном плейлисте.

#### 2.2.12 Параллелизм

Приложение однопоточное для учебного объема. Swing-компоненты обновляются в Event Dispatch Thread. Долгие операции или расширение коллекции должны сначала проверить асинхронную загрузку и не нарушить Event Dispatch Thread.

#### 2.2.13 Паттерны

Применяются MVC для UI-архитектуры, Observer для обновления представления, Repository для доступа к данным и Strategy или простой файл-сервис для формата экспорта.

#### 2.2.14 Развёртывание

TuneBox развёртывается как один исполняемый JAR или Java-приложение IDE. База данных и экспортируемые файлы находятся в каталогах на локальном компьютере. Отдельный сервер или сетевой сервис не требуется.

#### 2.2.15 Ресурсы

Основные ограниченные ресурсы: память для коллекции до учебного объема, открытое JDBC-соединение и дескриптор файла экспорта. Соединение закрывается через try-with-resources, а NFR-1 проверяется при объеме до 100 треков.

## 3. Проектные представления

### 3.1 Контекст TuneBox

- **ID**: V-001
- **Title**: Контекст десктопного приложения TuneBox
- **Viewpoint**: Context
- **Representation**:

```mermaid
flowchart LR
    U[Пользователь] -->|команды и параметры| T[TuneBox]
    T -->|таблица и уведомления| U
    T -->|SQL| DB[(Локальная SQLite-база)]
    T -->|M3U-файл| FS[(Локальная файловая система)]
```

- **Requirements**: FR-1, FR-2, FR-3, FR-4, NFR-2
- **More Information**: граница проекта исключает воспроизведение аудио и сетевую синхронизацию.

### 3.2 Компонентная структура

- **ID**: V-002
- **Title**: Разделение TuneBox на MVC-модули
- **Viewpoint**: Composition, Structure
- **Representation**:

```mermaid
flowchart TD
    View[Swing View] --> Controller[Controller]
    Controller --> Model[Domain Model]
    Controller --> Repository[Repository Interface]
    Repository --> SQLite[SQLite Repository]
    SQLite --> DB[(tunebox.db)]
    Controller --> Exporter[Export Service]
    Exporter --> FS[(M3U-файл)]
```

- **Requirements**: FR-1, FR-2, FR-3, FR-4
- **More Information**: ADR-0002 и принцип разделения UI от JDBC-доступа.

### 3.3 Доменная модель

- **ID**: V-003
- **Title**: Классы плейлистов и треков
- **Viewpoint**: Logical
- **Representation**:

```mermaid
classDiagram
    class Playlist {
        +Long id
        +String name
        +create()
        +rename()
        +remove()
    }
    class Track {
        +Long id
        +TrackMetadata metadata
    }
    class TrackMetadata {
        +String title
        +String artist
        +String genre
        +int durationSeconds
    }
    class PlaylistTrack {
        +int position
    }
    Playlist "1" --> "0..*" PlaylistTrack
    PlaylistTrack "*" --> "1" Track
    Track *-- TrackMetadata
```

- **Requirements**: FR-1, FR-2
- **More Information**: Реализация должна валидировать название плейлиста и обязательные поля метаданных трека.

### 3.4 Информационная модель

- **ID**: V-004
- **Title**: Локальная схема SQLite
- **Viewpoint**: Information
- **Representation**:

```mermaid
erDiagram
    PLAYLIST ||--o{ PLAYLIST_TRACK : contains
    TRACK ||--o{ PLAYLIST_TRACK : linked_to
    PLAYLIST {
        INTEGER id PK
        TEXT name UK
    }
    TRACK {
        INTEGER id PK
        TEXT title
        TEXT artist
        TEXT genre
        INTEGER duration_seconds
    }
    PLAYLIST_TRACK {
        INTEGER playlist_id PK,FK
        INTEGER track_id PK,FK
        INTEGER position
    }
```

- **Requirements**: FR-1, FR-2, NFR-1
- **More Information**: Индексы нужны для title, artist и genre. Порядок position уникален в пределах плейлиста.

### 3.5 Контракты репозиториев

- **ID**: V-005
- **Title**: Интерфейсы управления данными
- **Viewpoint**: Interface
- **Representation**:

| Интерфейс | Основные операции | Ошибки |
|-----------|-------------------|--------|
| PlaylistRepository | create(name), rename(id, name), delete(id), findAll() | duplicate name, not found |
| TrackRepository | add(track), update(track), delete(id), search(query, genre) | invalid metadata, not found |
| PlaylistExportService | export(playlistId, target) | no selection, IO error |

- **Requirements**: FR-1, FR-2, FR-3, FR-4
- **More Information**: Контракты не зависят от Swing и могут тестироваться unit-тестами.

### 3.6 Сценарий создания плейлиста

- **ID**: V-006
- **Title**: Последовательность создания плейлиста
- **Viewpoint**: Interaction
- **Representation**:

```mermaid
sequenceDiagram
    actor User
    participant View
    participant Controller
    participant Model
    participant Repository
    participant DB
    User->>View: Ввести название и нажать Создать
    View->>Controller: createPlaylist(name)
    Controller->>Model: validate(name)
    Model->>Repository: create(name)
    Repository->>DB: INSERT playlist
    DB-->>Repository: playlist id
    Repository-->>Model: Playlist
    Model-->>View: notifyChanged()
    View-->>User: Показать новый плейлист
```

- **Requirements**: FR-1
- **More Information**: Дубликат или пустое имя должны завершиться понятным сообщением и без записи в базу.

### 3.7 Сценарий поиска и экспорта

- **ID**: V-007
- **Title**: Поиск, фильтрация и экспорт
- **Viewpoint**: Interaction, Algorithm
- **Representation**:

```mermaid
sequenceDiagram
    actor User
    participant View
    participant Controller
    participant Repository
    User->>View: Ввести подстроку и жанр
    View->>Controller: search(query, genre)
    Controller->>Repository: search(query, genre)
    Repository-->>Controller: список Track
    Controller-->>View: обновить TableModel
    User->>View: Выбрать плейлист и Экспорт
    View->>Controller: export(selectedId)
    Controller->>Controller: создать M3U-файл
    Controller-->>User: Сообщить о результате
```

- **Requirements**: FR-3, FR-4, NFR-1
- **More Information**: Для набора до 100 треков весь цикл UI должен завершаться не более чем за 100 мс.

### 3.8 Алгоритм фильтрации

- **ID**: V-008
- **Title**: Поиск по подстроке и жанру
- **Viewpoint**: Algorithm
- **Representation**:

```text
ВХОД: query - текст поиска, genre - выбранный жанр
1. Нормализовать query удалением лишних пробелов и приведением к нижнему регистру.
2. Если query пустой, искать по всем названиям и исполнителям.
3. Если genre выбран, добавить условие TRACK.genre = genre.
4. Выполнить поиск по title или artist с оператором LIKE.
5. Вернуть треки, отсортированные по title.
ВЫХОД: отфильтрованный список треков
ОШИБКА: при сбое базы вернуть понятное сообщение и сохранить текущее представление таблицы.
```

- **Requirements**: FR-3, NFR-1
- **More Information**: Для малой коллекции допустим поиск в памяти, но источник данных должен оставаться репозиторием.

### 3.9 Развёртывание

- **ID**: V-009
- **Title**: Развёртывание локальной десктопной системы
- **Viewpoint**: Deployment
- **Representation**:

```mermaid
flowchart TB
    subgraph PC[Рабочая станция пользователя]
        JAR[TuneBox Java-приложение]
        DB[(tunebox.db)]
        EXP[Каталог экспортов]
    end
    JAR -->|JDBC| DB
    JAR -->|M3U UTF-8| EXP
```

- **Requirements**: FR-1, FR-2, FR-4
- **More Information**: Сервер базы данных, веб-сервер и внешние API не используются.

### 3.10 Динамика интерфейса

- **ID**: V-010
- **Title**: Состояния главного окна и выбора плейлиста
- **Viewpoint**: State Dynamics
- **Representation**:

```mermaid
stateDiagram-v2
    [*] --> NoSelection
    NoSelection --> PlaylistSelected: selectPlaylist
    PlaylistSelected --> Filtering: enterFilter
    Filtering --> PlaylistSelected: clearFilter
    PlaylistSelected --> NoSelection: clearSelection
    PlaylistSelected --> [*]: closeApp
```

- **Requirements**: FR-1, FR-3
- **More Information**: Экспорт и удаление треков блокируются при NoSelection.

## 4. Решения

### ADR-0001: Локальное хранение в SQLite

- **ID**: 0001
- **Title**: Локальное хранение плейлистов и метаданных в SQLite
- **Context**: Требуется сохранять плейлисты и метаданные треков между запусками и обеспечивать целостность связей.
- **Options**: SQLite с JDBC, JSON-файлы, хранение только в памяти.
- **Outcome**: Выбран SQLite с JDBC, поскольку он поддерживает внешние ключи, локальное развертывание и SQL-фильтрацию без отдельного сервера.
- **More Information**: [ADR-0001](../adr/0001-local-persistence-for-tunebox.md). Адресует FR-1, FR-2 и NFR-1.

### ADR-0002: MVC и Java Swing

- **ID**: 0002
- **Title**: Разделение TuneBox по шаблону MVC с Java Swing
- **Context**: UI должен быть темным, понятным и отделенным от доменной логики и доступа к базе.
- **Options**: Swing MVC, монолитный Swing-класс, JavaFX MVC.
- **Outcome**: Выбран Swing MVC с TableModel, поскольку стек соответствует Java-проекту и упрощает тестирование и сопровождение.
- **More Information**: [ADR-0002](../adr/0002-mvc-with-java-swing-for-desktop-ui.md). Адресует FR-1–FR-4 и NFR-1–NFR-2.

### ADR-0003: Экспорт в M3U

- **ID**: 0003
- **Title**: Экспорт плейлистов TuneBox в формате M3U
- **Context**: Выбранный плейлист нужно сохранять во внешний файл в распространенном и простом формате.
- **Options**: M3U, CSV, JSON.
- **Outcome**: Выбран M3U, поскольку формат сохраняет упорядоченный набор треков и совместим с типичными медиаплеерами.
- **More Information**: [ADR-0003](../adr/0003-m3u-export-format-for-playlists.md). Адресует FR-4 и косвенно FR-2.

## 5. Приложения

### Приложение A: Словарь данных

| Сущность | Ключевые поля | Ограничения |
|----------|---------------|-------------|
| Playlist | id, name | name не пустое и уникальное |
| Track | id, title, artist, genre, duration_seconds | duration_seconds больше или равна нулю |
| PlaylistTrack | playlist_id, track_id, position | уникальная комбинация плейлиста и трека; position определяет порядок |

### Приложение B: Матрица трассируемости требований

| Требование | Проектные представления | Реализующие решения |
|------------|-------------------------|---------------------|
| FR-1 | V-002, V-003, V-004, V-006 | ADR-0001, ADR-0002 |
| FR-2 | V-002, V-003, V-004 | ADR-0001, ADR-0002 |
| FR-3 | V-002, V-007, V-008, V-010 | ADR-0001, ADR-0002 |
| FR-4 | V-002, V-005, V-007, V-009 | ADR-0002, ADR-0003 |
| NFR-1 | V-004, V-007, V-008 | ADR-0001 |
| NFR-2 | V-001, V-002 | ADR-0002 |
