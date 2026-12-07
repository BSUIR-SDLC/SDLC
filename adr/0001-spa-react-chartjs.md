---
status: "accepted"
date: 2026-11-27
decision-makers: Д.Г. Тишкевич (Архитектор), Напарник (Заказчик)
---

# ADR-0001: Выбор стека React + TypeScript + Chart.js и объектной модели виджетов

## Итог решения
Выбрана связка **React + TypeScript + Chart.js** с разделением интерфейса подписки на поток данных (`ITelemetryStream`) и базового класса отрисовки графика (`ChartWidget`).

## Механизмы построения связей статической структуры (дополнение ЛР № 6)
1. **Инверсия зависимостей через интерфейсы:** `ChartWidget` и `TelemetryDashboardView` не зависят напрямую от реализации WebSocket-транспорта в `RuleEngineClient`. Вместо этого они используют интерфейс `ITelemetryStream` (связь зависимости `<<use>>`) и реализуют интерфейс обратного вызова `ITelemetryCallback` (`..|>`).
2. **Агрегация в контроллере:** `IoTPanelController` (наследник `BaseController`) удерживает ссылки агрегации (`o--`) на `TelemetryDashboardView` (`-dashboardView`) и `RuleEngineClient` (`-apiClient`), координируя передачу потока данных при инициализации экрана (`onInit()`) и освобождение ресурсов при размонтировании (`onDestroy()`).
