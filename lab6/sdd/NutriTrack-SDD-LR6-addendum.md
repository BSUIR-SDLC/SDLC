# Дополнение к SDD NutriTrack: модели статической структуры системы

**Версия дополнения:** 1.0  
**Дата:** 10.12.2026  
**Основа:** `sdd/NutriTrack-SDD.md`, версия 1.2; `sdd/NutriTrack-SDD-LR5-addendum.md`, версия 1.0; `srs/NutriTrack-SRS-v0.3.md`.

## 1. Назначение

Дополнение фиксирует модели статической структуры настольного Java/Swing-приложения **NutriTrack**, подготовленные в рамках лабораторной работы № 6 («Моделирование статической структуры системы на языке UML»). Оно дополняет основное описание проектирования `sdd/NutriTrack-SDD.md` и динамические модели ЛР5, детализируя объектную модель, компонентную архитектуру и структуру артефактов развёртывания.

## 2. Диаграмма классов

Диаграмма `docs/diagrams/ClassDiagram.jpg` описывает внутреннюю объектную структуру NutriTrack в разрезе шести пакетов: `entities`, `ui`, `controllers`, `services`, `repositories` и `storage`.

![Диаграмма классов NutriTrack](../docs/diagrams/ClassDiagram.jpg)

### 2.1. Пакет `entities` (модель предметной области)

| Элемент | Тип | Ключевые атрибуты и операции | Назначение |
|---|---|---|---|
| `entities::BaseEntity` | `abstract class` | `# id : int`, `# createdAt : LocalDate`, `+ getId() : int` | Базовый класс доменных сущностей с идентификатором и датой создания |
| `entities::MealType` | `«enumeration»` | `BREAKFAST`, `LUNCH`, `DINNER`, `SNACK` | Перечисление типов приёмов пищи |
| `entities::Product` | `class` (наследует `BaseEntity`) | `- name : String`, `- caloriesPer100g : double`, `- proteinsPer100g : double`, `- fatsPer100g : double`, `- carbsPer100g : double`; `+ calculateForWeight(grams: double) : NutritionInfo` | Справочная сущность продукта и расчёт КБЖУ на заданный вес |
| `entities::FoodEntry` | `class` (наследует `BaseEntity`) | `- quantity : double`, `- date : LocalDate`, `- meal : MealType`, `- calories : double`, `- proteins : double`, `- fats : double`, `- carbohydrates : double`; `+ updateQuantity(quantity: double) : void {final}`, `+ applyNutrition(info: NutritionInfo) : void` | Запись дневника питания; связана ассоциацией `- product` с `Product` |
| `entities::NutritionInfo` | `class` | `+ calories : double`, `+ proteins : double`, `+ fats : double`, `+ carbohydrates : double` | Объект-значение с рассчитанными показателями КБЖУ |
| `entities::MealPlan` | `class` (наследует `BaseEntity`) | `- startDate : LocalDate`, `- endDate : LocalDate`, `- title : String`; `+ getDurationDays() : int` | План питания на период; агрегирует `PlannedMeal` (`- meals`) |
| `entities::PlannedMeal` | `class` | `- id : int`, `- date : LocalDate`, `- meal : MealType`, `- servings : double`, `- note : String` | Отдельный запланированный приём пищи в составе `MealPlan` |

### 2.2. Пакеты `ui`, `controllers`, `services`, `repositories`, `storage`

- **`ui::MainWindow`** (`- selectedDate : LocalDate`; `+ showDiary()`, `+ showMealPlan()`, `+ showStatistics()`, `+ exportReport()`) — главное окно графического интерфейса Swing; связано ассоциацией (`- controller`) с `controllers::FoodDiaryController`.
- **`controllers::FoodDiaryController`** (`- diaryService : IFoodDiaryService`, `- calculator : NutritionCalculator`, `- reportExporter : PdfReportExporter`; `+ onAddEntry(...)`, `+ onDeleteEntry(entryId: int)`, `+ onExportPdf(date: LocalDate, filePath: String)`) — принимает команды от интерфейса и делегирует выполнение прикладному уровню.
- **`«interface» services::IFoodDiaryService`** — контракт операций дневника (`addEntry`, `editEntry`, `deleteEntry`, `getEntriesByDate`).
- **`services::FoodDiaryService`** — реализует `IFoodDiaryService`, выполняет валидацию (`validateEntry(entry: FoodEntry) : boolean`), агрегирует `NutritionCalculator` (`- calculator`) и обращается к хранилищу через `IFoodEntryRepository` (`- entryRepository`).
- **`services::NutritionCalculator`** (`- roundingScale : int = 2`; `+ calculateNutrition(product, quantity) : NutritionInfo`, `+ calculateDailyTotals(entries) : NutritionInfo`) — рассчитывает КБЖУ для записи и дневных итогов.
- **`services::PdfReportExporter`** (`- defaultEncoding : String = "UTF-8"`; `+ exportSummaryToPdf(date, totals, outputPath) : boolean`) — формирует PDF-отчёт по дневной сводке.
- **`«interface» repositories::IFoodEntryRepository`** — контракт доступа к записям дневника (`save`, `update`, `deleteById`, `findByDate`).
- **`storage::LocalStorage`** (`- filePath : String = "nutrition-data.json"`; реализует `IFoodEntryRepository`; внутренние операции `- loadFromDisk()`, `- saveToDisk()`) — локальное файловое хранилище в формате JSON.

### 2.3. Отношения между классами

- **Обобщение (`--|>`)**: `Product`, `FoodEntry`, `MealPlan` наследуют `BaseEntity`.
- **Реализация (`..|>`)**: `FoodDiaryService` реализует `IFoodDiaryService`; `LocalStorage` реализует `IFoodEntryRepository`.
- **Агрегация (`o--`)**: `MealPlan` агрегирует `PlannedMeal` (`- meals`); `FoodDiaryService` агрегирует `NutritionCalculator` (`- calculator`).
- **Ассоциации**: `MainWindow -> FoodDiaryController`, `FoodDiaryController -> IFoodDiaryService / NutritionCalculator / PdfReportExporter`, `FoodDiaryService -> IFoodEntryRepository`, `FoodEntry -> Product`.
- **Зависимости (`«use»`)**: использование `MealType` классами `FoodEntry`, `PlannedMeal`, `IFoodDiaryService`; использование `NutritionInfo` классами `FoodEntry`, `NutritionCalculator`, `PdfReportExporter`.

## 3. Диаграмма компонентов

Диаграмма `docs/diagrams/ComponentDiagram.png` отражает логическое разбиение NutriTrack на три подсистемы (`«subsystem»`), взаимодействующие через порты и интерфейсы.

![Диаграмма компонентов NutriTrack](../docs/diagrams/ComponentDiagram.png)

1. **`«subsystem» Пользовательский уровень`**
   - Предоставляемые интерфейсы на внешних портах: `ShowDiary`, `ManagePlan`, `ExportReport` (делегируются внутрь компоненту `:SwingUI`).
   - Внутренние компоненты: `:SwingUI`, `:FoodDiaryController`, `:MealPlanController`, `:ReportController`.
   - Требуемые интерфейсы на внешних портах: `IApplicationServices` (от `:FoodDiaryController`), `IPlanServices` (от `:MealPlanController`), `IReportServices` (от `:ReportController`).
2. **`«subsystem» Прикладной уровень`**
   - Предоставляемые интерфейсы на внешних портах: `IApplicationServices` (делегируется `:FoodDiaryService`, связанному с `:NutritionCalculator`), `IPlanServices` (делегируется `:MealPlanService`), `IReportServices` (делегируется `:ReportService`, связанному с `:PdfReportExporter`).
   - Требуемый интерфейс на внешнем порту: `IDataAccess`.
3. **`«subsystem» Уровень хранения данных`**
   - Предоставляемый интерфейс на внешнем порту: `IDataAccess`.
   - Внутренние компоненты: `:FoodEntryRepository`, `:ProductRepository`, `:MealPlanRepository`, работающие поверх `:LocalStorage`.

## 4. Диаграмма развёртывания

Диаграмма `docs/diagrams/DeploymentDiagram.png` описывает физическую упаковку программных артефактов настольного приложения NutriTrack на локальном компьютере пользователя (в среде JRE/JVM без внешних серверов и удалённых СУБД).

![Диаграмма развёртывания NutriTrack](../docs/diagrams/DeploymentDiagram.png)

- **Основной исполняемый артефакт:** `«artifact» nutritrack-app.jar`.
- **Вложенная структура `«folder» resources`:**
  - `«file» nutrition-data.json` — локальный файл хранения данных дневника, продуктов и планов питания;
  - `«folder» config` → `«file» config.properties` — параметры конфигурации приложения;
  - `«folder» lib` → `«library» swing-ui.jar`, `«library» nutrition-logic.jar`, `pdf-report-lib.jar` — библиотеки графического интерфейса, расчётной логики и экспорта в PDF.
- **Манифестация (`«manifest»`) и связность компонентов:**
  - артефакты внутри `nutritrack-app.jar` манифестируют компоненты `SwingUI`, `FoodDiaryService` и `NutritionCalculator`;
  - взаимодействие компонентов показано через интерфейсы «шар-гнездо» (ball-and-socket): `IDiaryView` (предоставляется `SwingUI`), `IDiaryService` (между `SwingUI` и `FoodDiaryService`) и `INutritionCalc` (между `FoodDiaryService` и `NutritionCalculator`).

## 5. Согласование с требованиями SRS и моделями ЛР5

| Элемент статической модели (ЛР6) | Связанные требования SRS | Связь с моделями ЛР5 |
|---|---|---|
| `FoodEntry`, `Product`, `IFoodDiaryService`, `FoodDiaryService` | REQ-FUNC-001, REQ-FUNC-002, REQ-FUNC-007 | Use Case (дневник), Activity, State (`FoodEntry`), Sequence |
| `NutritionCalculator`, `NutritionInfo`, `INutritionCalc` | REQ-FUNC-003, REQ-FUNC-005 | Use Case (расчёт КБЖУ, статистика), Sequence |
| `MealPlan`, `PlannedMeal`, `MealPlanController`, `MealPlanService`, `IPlanServices` | REQ-FUNC-004 | Use Case (недельное планирование) |
| `IFoodEntryRepository`, `LocalStorage`, `IDataAccess`, `nutrition-data.json` | REQ-FUNC-006 | Sequence (локальное хранилище) |
| `PdfReportExporter`, `ReportController`, `ReportService`, `IReportServices`, `pdf-report-lib.jar` | REQ-FUNC-008 | Use Case (PDF-отчёт) |

## 6. Ограничения модели

Диаграммы фиксируют согласованную проектную структуру классов, компонентов и артефактов развёртывания. Имена классов в данном документе приведены в соответствие с итоговой диаграммой классов (`Product`, `FoodEntry`, `NutritionInfo`, `MealType`, `MealPlan`, `PlannedMeal`, `FoodDiaryService`, `NutritionCalculator`, `PdfReportExporter`, `LocalStorage`). Локальное хранилище реализовано файлом `nutrition-data.json` без выделения отдельного серверного узла.
