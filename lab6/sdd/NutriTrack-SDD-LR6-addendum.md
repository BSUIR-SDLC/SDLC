# Дополнение к SDD NutriTrack: модели статической структуры системы

**Версия дополнения:** 1.0  
**Дата:** 10.12.2026  
**Основа:** `sdd/NutriTrack-SDD.md` (версия 1.2), `sdd/NutriTrack-SDD-LR5-addendum.md` (версия 1.0), `srs/NutriTrack-SRS-v0.3.md`.

## 1. Назначение

Настоящее дополнение фиксирует модели статической структуры настольного Java/Swing-приложения **NutriTrack**, разработанные в рамках лабораторной работы № 6 («Моделирование статической структуры системы на языке UML»). Документ дополняет основное описание проектирования SDD и динамические модели ЛР5, детализируя объектную модель, компонентную архитектуру и структуру артефактов развёртывания.

## 2. Диаграмма классов

![Диаграмма классов NutriTrack](../diagrams/ClassDiagram.jpg)

Диаграмма классов (`lab6/diagrams/ClassDiagram.jpg`) описывает внутреннюю объектную структуру NutriTrack, разделённую на шесть логических пакетов: `entities`, `ui`, `controllers`, `services`, `repositories` и `storage`.

### 2.1. Пакет `entities` (сущности предметной области)

| Элемент | Тип | Ключевые атрибуты и операции | Назначение |
|---|---|---|---|
| `entities::BaseEntity` | `abstract class` | `# id : int`, `# createdAt : LocalDate`, `+ getId() : int` | Базовый класс доменных сущностей с идентификатором и датой создания |
| `entities::MealType` | `«enumeration»` | `BREAKFAST`, `LUNCH`, `DINNER`, `SNACK` | Перечисление типов приёмов пищи |
| `entities::Product` | `class` (наследует `BaseEntity`) | `- name : String`, `- caloriesPer100g : double`, `- proteinsPer100g : double`, `- fatsPer100g : double`, `- carbsPer100g : double`; `+ calculateForWeight(grams: double) : NutritionInfo` | Справочная сущность продукта и расчёт КБЖУ на заданный вес |
| `entities::FoodEntry` | `class` (наследует `BaseEntity`) | `- quantity : double`, `- date : LocalDate`, `- meal : MealType`, `- calories : double`, `- proteins : double`, `- fats : double`, `- carbohydrates : double`; `+ updateQuantity(quantity: double) : void {final}`, `+ applyNutrition(info: NutritionInfo) : void` | Запись дневника питания, связанная с `Product` (`- product`) |
| `entities::NutritionInfo` | `class` | `+ calories : double`, `+ proteins : double`, `+ fats : double`, `+ carbohydrates : double` | Объект-значение (DTO) с рассчитанными показателями КБЖУ |
| `entities::MealPlan` | `class` (наследует `BaseEntity`) | `- startDate : LocalDate`, `- endDate : LocalDate`, `- title : String`; `+ getDurationDays() : int` | План питания на период; агрегирует `PlannedMeal` (`- meals`) |
| `entities::PlannedMeal` | `class` | `- id : int`, `- date : LocalDate`, `- meal : MealType`, `- servings : double`, `- note : String` | Отдельный запланированный приём пищи в составе `MealPlan` |

### 2.2. Пакеты `ui` и `controllers` (представление и управление)

- **`ui::MainWindow`** (`- selectedDate : LocalDate`; `+ showDiary()`, `+ showMealPlan()`, `+ showStatistics()`, `+ exportReport()`) — главное окно Swing-интерфейса. Связано ассоциацией (`- controller`) с `controllers::FoodDiaryController`.
- **`controllers::FoodDiaryController`** (`- diaryService : IFoodDiaryService`, `- calculator : NutritionCalculator`, `- reportExporter : PdfReportExporter`; `+ onAddEntry(...)`, `+ onDeleteEntry(entryId: int)`, `+ onExportPdf(date: LocalDate, filePath: String)`) — принимает пользовательские команды от UI и делегирует выполнение прикладному уровню.

### 2.3. Пакеты `services`, `repositories` и `storage` (прикладная логика и хранение)

- **`«interface» services::IFoodDiaryService`** — контракт операций дневника (`addEntry`, `editEntry`, `deleteEntry`, `getEntriesByDate`).
- **`services::FoodDiaryService`** — реализует `IFoodDiaryService`, выполняет валидацию (`validateEntry(entry: FoodEntry) : boolean`), агрегирует `NutritionCalculator` (`- calculator`) и обращается к хранилищу через `IFoodEntryRepository` (`- entryRepository`).
- **`services::NutritionCalculator`** (`- roundingScale : int = 2`; `+ calculateNutrition(product, quantity) : NutritionInfo`, `+ calculateDailyTotals(entries) : NutritionInfo`) — выполняет расчёт КБЖУ для отдельной записи и дневных итогов.
- **`services::PdfReportExporter`** (`- defaultEncoding : String = "UTF-8"`; `+ exportSummaryToPdf(date, totals, outputPath) : boolean`) — формирует PDF-отчёт по дневной сводке.
- **`«interface» repositories::IFoodEntryRepository`** — контракт доступа к записям (`save`, `update`, `deleteById`, `findByDate`).
- **`storage::LocalStorage`** (`- filePath : String = "nutrition-data.json"`; реализует `IFoodEntryRepository`, внутренние методы `- loadFromDisk()`, `- saveToDisk()`) — локальное файловое хранилище в формате JSON.

### 2.4. Ключевые отношения на диаграмме классов

- **Обобщение (`--|>`)**: `Product`, `FoodEntry`, `MealPlan` наследуют `BaseEntity`.
- **Реализация интерфейса (`..|>`)**: `FoodDiaryService` реализует `IFoodDiaryService`; `LocalStorage` реализует `IFoodEntryRepository`.
- **Агрегация (`o--`)**: `MealPlan` агрегирует `PlannedMeal` (`- meals`); `FoodDiaryService` агрегирует `NutritionCalculator` (`- calculator`).
- **Ассоциации**: `MainWindow -> FoodDiaryController`, `FoodDiaryController -> IFoodDiaryService / NutritionCalculator / PdfReportExporter`, `FoodDiaryService -> IFoodEntryRepository`, `FoodEntry -> Product`.
- **Зависимости (`«use»`)**: использование `MealType` классами `FoodEntry`, `PlannedMeal`, `IFoodDiaryService`; использование `NutritionInfo` классами `FoodEntry`, `NutritionCalculator`, `PdfReportExporter`.

## 3. Диаграмма компонентов

![Диаграмма компонентов NutriTrack](../diagrams/ComponentDiagram.png)

Диаграмма компонентов (`lab6/diagrams/ComponentDiagram.png`) отражает разбиение NutriTrack на три логические подсистемы (`«subsystem»`), взаимодействующие строго через порты и интерфейсы:

1. **`«subsystem» Пользовательский уровень`**
   - **Предоставляемые интерфейсы (внешние порты):** `ShowDiary`, `ManagePlan`, `ExportReport` — делегируются внутрь компоненту `:SwingUI`.
   - **Внутренние компоненты:** `:SwingUI`, `:FoodDiaryController`, `:MealPlanController`, `:ReportController`.
   - **Требуемые интерфейсы (внешние порты):** `IApplicationServices` (от `:FoodDiaryController`), `IPlanServices` (от `:MealPlanController`), `IReportServices` (от `:ReportController`).
2. **`«subsystem» Прикладной уровень`**
   - **Предоставляемые интерфейсы:** `IApplicationServices` (делегируется `:FoodDiaryService`, который связан с `:NutritionCalculator`), `IPlanServices` (делегируется `:MealPlanService`), `IReportServices` (делегируется `:ReportService`, связанному с `:PdfReportExporter`).
   - **Требуемый интерфейс:** `IDataAccess` (подключение к уровню хранения данных).
3. **`«subsystem» Уровень хранения данных`**
   - **Предоставляемый интерфейс:** `IDataAccess`.
   - **Внутренние компоненты:** `:FoodEntryRepository`, `:ProductRepository`, `:MealPlanRepository`, объединённые через локальное хранилище `:LocalStorage`.

## 4. Диаграмма развёртывания

![Диаграмма развёртывания NutriTrack](../diagrams/DeploymentDiagram.png)

Диаграмма развёртывания (`lab6/diagrams/DeploymentDiagram.png`) показывает физическую упаковку программных артефактов настольного приложения NutriTrack на локальном ПК пользователя (в среде JRE/JVM без внешних серверов и удалённых СУБД):

- **Основной исполняемый артефакт:** `«artifact» nutritrack-app.jar`.
- **Вложенная структура `«folder» resources`:**
  - `«file» nutrition-data.json` — файл локального хранения данных дневника, продуктов и планов питания;
  - `«folder» config` → `«file» config.properties` — параметры конфигурации приложения;
  - `«folder» lib` → `«library» swing-ui.jar`, `«library» nutrition-logic.jar`, `pdf-report-lib.jar` — модульные библиотеки интерфейса, расчётной логики и экспорта в PDF.
- **Отношения манифестации (`«manifest»`) и связность компонентов во время выполнения:**
  - артефакты внутри `nutritrack-app.jar` манифестируют программные компоненты `SwingUI`, `FoodDiaryService` и `NutritionCalculator`;
  - компоненты соединяются через интерфейсы типа «шар-гнездо» (ball-and-socket): `IDiaryView` (предоставляемый `SwingUI`), `IDiaryService` (между `SwingUI` и `FoodDiaryService`), `INutritionCalc` (между `FoodDiaryService` и `NutritionCalculator`).

## 5. Согласование с требованиями SRS и моделями ЛР5

| Элемент статической модели (ЛР6) | Связанные требования SRS | Связь с моделями ЛР5 |
|---|---|---|
| `FoodEntry`, `Product`, `IFoodDiaryService`, `FoodDiaryService` | REQ-FUNC-001, REQ-FUNC-002, REQ-FUNC-007 | Use Case (дневник), Activity, State (`FoodEntry`), Sequence |
| `NutritionCalculator`, `NutritionInfo`, `INutritionCalc` | REQ-FUNC-003, REQ-FUNC-005 | Use Case (расчёт КБЖУ, статистика), Sequence |
| `MealPlan`, `PlannedMeal`, `MealPlanController`, `MealPlanService`, `IPlanServices` | REQ-FUNC-004 | Use Case (недельное планирование) |
| `IFoodEntryRepository`, `LocalStorage`, `IDataAccess`, `nutrition-data.json` | REQ-FUNC-006 | Sequence (локальное хранилище) |
| `PdfReportExporter`, `ReportController`, `ReportService`, `IReportServices`, `pdf-report-lib.jar` | REQ-FUNC-008 | Use Case (PDF-отчёт) |
