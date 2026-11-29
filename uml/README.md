# UML-модель динамического поведения GameShelf

Модель построена по SRS 0.4 и SDD в лабораторной работе № 5. Диаграммы описаны текстом на PlantUML (решение ADR-0008) в строгой нотации UML 2.5: узлы решения – ромбы со сторожевыми условиями в квадратных скобках, линии жизни – прямоугольники «имя:Класс», условие расширения – примечание к связи extend, каждая диаграмма – в рамке с видом и номером (`use case UCD-01`, `activity AD-01`, `state machine SM-01`, `sd SD-01`); на диаграмме вариантов использования у каждого актёра и прецедента есть краткое описание. Готовые изображения: PNG в `img/` (для SDD и просмотра на GitHub) и векторные PDF в `pdf/` (для печати и сдачи).

| Диаграмма | Исходник | PDF | Что показывает | Представление SDD |
|-----------|----------|-----|----------------|-------------------|
| UCD-01 Варианты использования | `src/uc-gameshelf.puml` | [uc-gameshelf.pdf](pdf/uc-gameshelf.pdf) | 5 актёров и 18 прецедентов с краткими описаниями, include/extend | 001-context |
| AD-01 Активность «Добавление игры» | `src/act-add-game.puml` | [act-add-game.pdf](pdf/act-add-game.pdf) | UC-01 с расширением UC-02 | 008-algorithm |
| AD-02 Активность «Учёт сессии таймером» | `src/act-session.puml` | [act-session.pdf](pdf/act-session.pdf) | UC-09, UC-08, UC-11 | 008-algorithm |
| SM-01 Состояния «Статус прохождения» | `src/st-game-status.puml` | [st-game-status.pdf](pdf/st-game-status.pdf) | Таблица 5.2 SRS | 009-state-dynamics |
| SM-02 Состояния «Игровая сессия» | `src/st-session.puml` | [st-session.pdf](pdf/st-session.pdf) | REQ-FUNC-006, REQ-REL-001 | 009-state-dynamics |
| SD-01 Последовательность «Запуск таймера» | `src/seq-start-timer.puml` | [seq-start-timer.pdf](pdf/seq-start-timer.pdf) | `SessionService.start` | 007-interaction |
| SD-02 Последовательность «Импорт Steam» | `src/seq-steam-import.puml` | [seq-steam-import.pdf](pdf/seq-steam-import.pdf) | Асинхронный импорт, UC-14, UC-16 | 007-interaction |

Описания актёров и прецедентов (краткое описание, предусловия, потоки событий, постусловия) – [use-cases.md](use-cases.md).

## Как обновить изображения

```bash
./uml/render.sh
```

Скрипт берёт PlantUML 1.2024.8 из локального репозитория Maven (при отсутствии скачивает его через `mvn dependency:get`), перерисовывает все PNG и, если установлен Google Chrome или Chromium, печатает векторные PDF (PlantUML → SVG → PDF). Graphviz не нужен: используется встроенная раскладка `smetana` (`src/_style.iuml`).

## Правила

- Имена классов на диаграммах последовательности совпадают с кодом (`SessionService`, `StatusService`, `SessionTimer`); при переименовании класса диаграмма меняется в том же pull request.
- Новый прецедент получает следующий номер UC-NN и описание в `use-cases.md`.
- PNG и PDF коммитятся вместе с исходником, чтобы диаграммы были видны на GitHub без сборки.
