# Описание дизайна программного обеспечения

Для IoTPanel — веб-панели мониторинга и управления IoT-устройствами и правилами автоматизации

Версия 0.4

Подготовил: Д.Г. Тишкевич

БГУИР, Военный факультет, кафедра ЭВМ

2026-11-27

## История изменений

| Name | Date | Reason For Changes | Version |
|------|------|--------------------|---------|
| Д.Г. Тишкевич | 2026-11-05 | Первоначальный SDD, архитектура подсистем и ADR (ЛР № 4) | 0.1 |
| Д.Г. Тишкевич | 2026-11-12 | Добавлены диаграммы динамического поведения UML: Use Case, Activity, State Machine, Sequence (ЛР № 5) | 0.3 |
| Д.Г. Тишкевич | 2026-11-27 | Добавлены диаграммы статической структуры UML: Class, Component, Deployment (ЛР № 6) | 0.4 |

---

## 3. Проектные представления (Design Views) — Статическая структура (ЛР № 6)

### DV-11: Логическая модель классов приложения (Logical View)
- **ID**: DV-11-ClassModel
- **Title**: Диаграмма классов клиентской и сетевой подсистем IoTPanel
- **Viewpoint**: Logical (раздел 2.2.3)
- **Representation**: Текстовая модель `uml/class-iotpanel.puml` и изображение `uml/img/uml_class_bw.png`. Отражает интерфейсы `ITelemetryStream` и `ITelemetryCallback`, реализацию коллбэка и наследование `TelemetryDashboardView` от `ChartWidget`, базовый контроллер `BaseController`, главный контроллер `IoTPanelController` и агрегацию сетевого клиента `RuleEngineClient`.
- **More Information**: Реализует требования `REQ-FUNC-002`, `REQ-FUNC-005`, `REQ-FUNC-007`, `REQ-REL-001`. Связано с `ADR-0001`.

### DV-12: Компонентная архитектура и интерфейсы взаимодействия (Composition & Interface View)
- **ID**: DV-12-ComponentArchitecture
- **Title**: Диаграмма компонентов и подсистем IoTPanel
- **Viewpoint**: Composition & Interface (разделы 2.2.2, 2.2.8)
- **Representation**: Текстовая модель `uml/component-iotpanel.puml` и изображение `uml/img/uml_component_bw.png`. Детализирует внутреннюю структуру подсистем `WebClient` (`:TelemetryView`, `:RuleBuilder`, `:AuthGuard`), `DeviceEmulator` (`:SensorSimulator`) и `RuleEngine` (`:RuleEvaluator`, `:CommandRouter`), порты, коннекторы делегирования и сборочные коннекторы типа «шар-гнездо» (`TelemetryWS`, `RulesAPI`, `CommandAPI`, `JwtToken`).
- **More Information**: Связано с `ADR-0002`, `ADR-0003`.

### DV-13: Артефакты сборки и манифестация компонентов (Deployment View)
- **ID**: DV-13-DeploymentManifestation
- **Title**: Диаграмма развёртывания и манифестации артефактов IoTPanel
- **Viewpoint**: Deployment (раздел 2.2.14)
- **Representation**: Текстовая модель `uml/deployment-iotpanel.puml` и изображение `uml/img/uml_deployment_bw.png`. Описывает структуру релизного архива `iotpanel_release.tar` (`deploy/docker-compose.yml`, `dist/web-client.js`, `dist/rule-engine.js`, `dist/iot-core-lib.js`) и отношения манифестации (`<<manifest>>`) к исполняемым компонентам `WebClient` и `RuleEngine`.
- **More Information**: Реализует требования `REQ-INST-001`, `REQ-BUILD-001`.
