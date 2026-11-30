
---

### 5. Статическая структура системы (UML Static Structure Models)

#### 5.1 Диаграмма классов (Class Diagram)
Определяет объектную декомпозицию модуля «IoT Device Emulator» (Вариант 8). Базовый абстрактный класс `SensorBase` задаёт общий интерфейс опроса датчиков (`read_value()`), который реализуют конкретные сенсоры `TemperatureSensor` и `MotionSensor` (наследование). Главный оркестратор `DeviceEmulator` владеет экземплярами состояния `DeviceState` и сенсоров по принципу композиции (`*--`), а также маршрутизирует запросы к `CommandController` (агрегация `o--`).

![Class Diagram](../docs/uml/static/class_diagram.png)

#### 5.2 Диаграмма компонентов (Component Diagram)
Отражает модульную архитектуру подсистемы `«subsystem» IoTDeviceEmulator` с изоляцией внешних границ через порты (`CLI_In`, `HTTP_Command_In`, `Telemetry_Out`) и формальные контракты (предоставляемые и требуемые интерфейсы `IConfig`, `IAuthValidator`, `IStateAccess`, `ITelemetryStream`, `ICommandEndpoint`).

![Component Diagram](../docs/uml/static/component_diagram.png)

#### 5.3 Диаграмма развёртывания (Deployment Diagram)
Показывает физическое распределение программных артефактов (`emulator_app.py`, `config.env`, стандартные библиотеки Python) внутри окружения выполнения `«executionEnvironment» Python 3.10+ Runtime` на узле `«device» Host Workstation / Server`, связь манифестации (`«manifest»`) с логическими компонентами и сетевое взаимодействие по протоколу HTTP/1.1 (TCP/IP, порт 8080) с внешним узлом мониторинга (`Rule Engine Service`).

![Deployment Diagram](../docs/uml/static/deployment_diagram.png)
