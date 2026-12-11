#!/usr/bin/env node
/**
 * Расчёт планов реализации (v1, v2, раунд 2 — сдвиг срока, v3 + junior),
 * проверка зависимостей/дедлайнов и генерация всех PNG-диаграмм для SDD и отчёта ЛР4.
 *
 * Выходные файлы (в sdd/images/):
 *   - plan.json
 *   - sdd-components.png
 *   - sdd-session-states.png
 *   - plan-v1.png
 *   - plan-v2.png
 *   - plan-r2-shift.png
 *   - plan-v3.png
 *
 * Запуск из корня репозитория:
 *   node sdd/tools/plan.mjs
 */

import fs from "node:fs";
import path from "node:path";
import os from "node:os";
import { execFileSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const SDD_DIR = path.resolve(__dirname, "..");
const IMAGES_DIR = path.join(SDD_DIR, "images");
fs.mkdirSync(IMAGES_DIR, { recursive: true });

// ============================================================ Параметры и фичи

const LEAD_CAP = 30;     // ч/нед
const LEAD_RATE = 30;    // BYN/ч
const JUNIOR_CAP = 20;   // ч/нед
const JUNIOR_RATE = 12;  // BYN/ч
const JUNIOR_COEF = 1.5; // коэффициент трудоёмкости junior
const DEADLINE_WEEK = 5; // конец итерации I5 (25.12.2026)

const ITER_LABELS = [
  { code: "I1", start: "23.11", end: "27.11" },
  { code: "I2", start: "30.11", end: "04.12" },
  { code: "I3", start: "07.12", end: "11.12" },
  { code: "I4", start: "14.12", end: "18.12" },
  { code: "I5", start: "21.12", end: "25.12" },
  { code: "I6", start: "28.12", end: "01.01" },
];
const TICK_DATES = ["23.11", "30.11", "07.12", "14.12", "21.12", "28.12", "04.01"];

const BASE_FEATURES = {
  F01: { id: "F01", title: "Ядро данных и атомарное хранилище", hours: 24, deps: [], prio: 10 },
  F02: { id: "F02", title: "Модуль тарификации (ITariffCalculator)", hours: 16, deps: ["F01"], prio: 10 },
  F03: { id: "F03", title: "Каркас GUI на WinAPI и Common Controls", hours: 20, deps: [], prio: 10 },
  F04: { id: "F04", title: "Въезд авто, контроль мест и дубликатов", hours: 14, deps: ["F01", "F02", "F03"], prio: 10 },
  F05: { id: "F05", title: "Таблица активных авто и счётчики мест", hours: 10, deps: ["F03", "F04"], prio: 10 },
  F06: { id: "F06", title: "Оформление выезда и расчёт оплаты", hours: 12, deps: ["F02", "F04"], prio: 10 },
  F07: { id: "F07", title: "Фильтрация списка по госномеру", hours: 6, deps: ["F05"], prio: 20 },
  F08: { id: "F08", title: "Окно неизменяемой истории стоянок", hours: 10, deps: ["F01", "F06"], prio: 20 },
  F09: { id: "F09", title: "Окно настроек тарифа и вместимости", hours: 8, deps: ["F01", "F02", "F03"], prio: 20 },
  F10: { id: "F10", title: "Сводка аналитики за текущую смену", hours: 8, deps: ["F05", "F08"], prio: 40 },
  F11: { id: "F11", title: "Модульные и краш-тесты хранилища", hours: 10, deps: ["F01", "F02", "F04", "F06"], prio: 20 },
  F12: { id: "F12", title: "Диагностика хранилища и бэкапы", hours: 10, deps: ["F01", "F03"], prio: 40 },
  F13: { id: "F13", title: "Ночной тариф (22–06) и суточный потолок", hours: 18, deps: ["F02", "F09"], prio: 20 },
  F14: { id: "F14", title: "Экспорт истории CSV и сменный отчёт", hours: 10, deps: ["F08"], prio: 30 },
  MENTOR: { id: "MENTOR", title: "Ввод junior в архитектуру (ADR-0005)", hours: 6, deps: ["F01", "F02", "F03"], prio: 0 },
};

// ============================================================ Расчёт расписаний

function scheduleSingle(name, order, overrides = {}) {
  const done = {};
  let cursor = 0;
  const tasks = [];
  for (const id of order) {
    const f = { ...BASE_FEATURES[id], ...(overrides[id] || {}) };
    const depEnd = f.deps.reduce((mx, d) => {
      if (!(d in done)) throw new Error(`[${name}] Зависимость ${d} не выполнена до ${id}`);
      return Math.max(mx, done[d]);
    }, 0);
    const start = Math.max(cursor, depEnd);
    const end = start + f.hours / LEAD_CAP;
    done[id] = end;
    cursor = end;
    tasks.push({
      id: f.id,
      title: f.title,
      role: "lead",
      prio: f.prio,
      baseHours: f.hours,
      hours: f.hours,
      start: +start.toFixed(4),
      end: +end.toFixed(4),
    });
  }
  const totalHours = tasks.reduce((s, t) => s + t.hours, 0);
  const totalWeeks = +(cursor).toFixed(2);
  const cost = totalHours * LEAD_RATE;
  const release = totalWeeks <= DEADLINE_WEEK ? "25.12.2026" : "01.01.2027";
  return { name, tasks, leadHours: totalHours, juniorHours: 0, totalWeeks, cost, release };
}

function scheduleV3() {
  const leadOrder = ["F01", "F03", "F02", "MENTOR", "F04", "F05", "F06", "F08", "F10", "F13", "F11"];
  const juniorOrder = ["F09", "F07", "F14"];
  const overrides = {
    F09: { prio: 30, deps: ["F01", "F02", "F03", "MENTOR"] },
    F10: { prio: 20 },
    F07: { deps: ["F05", "MENTOR"] },
    F14: { deps: ["F08", "MENTOR"] },
    F11: { deps: ["F01", "F02", "F04", "F06", "F13"] },
  };

  // Итеративное моделирование по приоритету списков с соблюдением зависимостей
  const done = {};
  let leadCursor = 0;
  let juniorCursor = 2.0; // junior выходит с начала I3 (07.12)
  const leadTasks = [];
  const juniorTasks = [];

  let li = 0, ji = 0;
  const allPlaced = () => li >= leadOrder.length && ji >= juniorOrder.length;

  while (!allPlaced()) {
    let progressed = false;

    if (li < leadOrder.length) {
      const id = leadOrder[li];
      const f = { ...BASE_FEATURES[id], ...(overrides[id] || {}) };
      if (f.deps.every((d) => d in done)) {
        const depEnd = f.deps.reduce((mx, d) => Math.max(mx, done[d]), 0);
        const start = Math.max(leadCursor, depEnd);
        const end = start + f.hours / LEAD_CAP;
        done[id] = end;
        leadCursor = end;
        leadTasks.push({
          id: f.id,
          title: f.title,
          role: id === "MENTOR" ? "mentor" : "lead",
          prio: f.prio,
          baseHours: f.hours,
          hours: f.hours,
          start: +start.toFixed(4),
          end: +end.toFixed(4),
        });
        li++;
        progressed = true;
      }
    }

    if (ji < juniorOrder.length) {
      const id = juniorOrder[ji];
      const f = { ...BASE_FEATURES[id], ...(overrides[id] || {}) };
      if (f.deps.every((d) => d in done)) {
        const depEnd = f.deps.reduce((mx, d) => Math.max(mx, done[d]), 0);
        const start = Math.max(juniorCursor, depEnd);
        const jHours = Math.round(f.hours * JUNIOR_COEF);
        const end = start + jHours / JUNIOR_CAP;
        done[id] = end;
        juniorCursor = end;
        juniorTasks.push({
          id: f.id,
          title: f.title,
          role: "junior",
          prio: f.prio,
          baseHours: f.hours,
          hours: jHours,
          start: +start.toFixed(4),
          end: +end.toFixed(4),
        });
        ji++;
        progressed = true;
      }
    }

    if (!progressed) {
      throw new Error("Обнаружена циклическая или неразрешимая зависимость в плане v3");
    }
  }

  const leadHours = leadTasks.reduce((s, t) => s + t.hours, 0);
  const juniorHours = juniorTasks.reduce((s, t) => s + t.hours, 0);
  const totalWeeks = +Math.max(leadCursor, juniorCursor).toFixed(2);
  const leadCost = leadHours * LEAD_RATE;
  const juniorCost = juniorHours * JUNIOR_RATE;
  const cost = leadCost + juniorCost;
  if (totalWeeks > DEADLINE_WEEK) {
    throw new Error(`План v3 вышел за дедлайн: ${totalWeeks} > ${DEADLINE_WEEK}`);
  }
  return {
    name: "v3",
    tasks: [...leadTasks, ...juniorTasks],
    leadHours,
    juniorHours,
    leadCost,
    juniorCost,
    totalWeeks,
    cost,
    release: "25.12.2026",
  };
}

const planV1 = scheduleSingle("v1", [
  "F01", "F03", "F02", "F04", "F05", "F06", "F07", "F08", "F09", "F11", "F10", "F12",
]);

const planV2 = scheduleSingle(
  "v2",
  ["F01", "F03", "F02", "F04", "F05", "F06", "F07", "F08", "F10", "F11", "F09", "F12"],
  {
    F10: { prio: 20 },
    F09: { prio: 30 },
    F12: { prio: 50, hours: 6, title: "Диагностика CRC32 и ручной бэкап (упр.)" },
  }
);

const planR2Shift = scheduleSingle(
  "r2-shift",
  ["F01", "F03", "F02", "F04", "F05", "F06", "F07", "F08", "F10", "F09", "F13", "F14", "F11"],
  {
    F10: { prio: 20 },
    F09: { prio: 30 },
    F11: { deps: ["F01", "F02", "F04", "F06", "F13"] },
  }
);

const planV3 = scheduleV3();

// Проверочные утверждения — гарантируют 100 % совпадение с sdd/plan.md и отчётом
function assertEq(actual, expected, msg) {
  if (actual !== expected) throw new Error(`Ошибка проверки (${msg}): получено ${actual}, ожидалось ${expected}`);
}
assertEq(planV1.leadHours, 148, "v1 hours");
assertEq(planV1.cost, 4440, "v1 cost");
assertEq(planV2.leadHours, 144, "v2 hours");
assertEq(planV2.cost, 4320, "v2 cost");
assertEq(planR2Shift.leadHours, 166, "r2-shift hours");
assertEq(planR2Shift.cost, 4980, "r2-shift cost");
assertEq(planV3.leadHours, 148, "v3 leadHours");
assertEq(planV3.juniorHours, 36, "v3 juniorHours");
assertEq(planV3.cost, 4872, "v3 cost");

fs.writeFileSync(
  path.join(IMAGES_DIR, "plan.json"),
  JSON.stringify({ v1: planV1, v2: planV2, r2_shift: planR2Shift, v3: planV3 }, null, 2),
  "utf8"
);

// ============================================================ SVG утилиты

function esc(s) {
  return String(s ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function prioColor(task) {
  if (task.role === "mentor") return { fill: "#7c3aed", stroke: "#5b21b6" };
  if (task.role === "junior") return { fill: "#0284c7", stroke: "#0369a1" };
  if (task.prio === 10) return { fill: "#1d4ed8", stroke: "#1e3a8a" };
  if (task.prio === 20) return { fill: "#0f766e", stroke: "#115e59" };
  if (task.prio === 30) return { fill: "#d97706", stroke: "#b45309" };
  return { fill: "#64748b", stroke: "#475569" };
}

// ============================================================ 1. Диаграмма компонентов SDD

function buildComponentsSvg() {
  const W = 1160;
  const H = 680;
  const s = `<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
  <defs>
    <marker id="arr" viewBox="0 0 12 12" refX="10" refY="6" markerWidth="9" markerHeight="9" orient="auto">
      <path d="M 1 1 L 10 6 L 1 11 z" fill="#1e293b"/>
    </marker>
    <marker id="arrOrange" viewBox="0 0 12 12" refX="10" refY="6" markerWidth="9" markerHeight="9" orient="auto">
      <path d="M 1 1 L 10 6 L 1 11 z" fill="#c2410c"/>
    </marker>
    <marker id="arrOpen" viewBox="0 0 12 12" refX="10" refY="6" markerWidth="10" markerHeight="10" orient="auto">
      <path d="M 1 1 L 10 6 L 1 11 z" fill="#ffffff" stroke="#1e293b" stroke-width="1.5"/>
    </marker>
  </defs>
  <style>
    text { font-family: "Segoe UI", Arial, sans-serif; }
  </style>
  <rect x="0" y="0" width="${W}" height="${H}" fill="#ffffff"/>
  <rect x="12" y="12" width="${W - 24}" height="${H - 24}" rx="6" fill="#ffffff" stroke="#334155" stroke-width="1.5"/>

  <!-- Заголовок -->
  <text x="${W / 2}" y="44" text-anchor="middle" font-size="18" font-weight="700" fill="#0f172a">Компонентная архитектура и граф зависимостей CMake — «ПаркУчёт» 1.0 (ADR-0005)</text>
  <text x="${W / 2}" y="65" text-anchor="middle" font-size="12.5" fill="#475569">Стрелки показывают направление зависимостей времени компиляции и компоновки (циклы запрещены)</text>

  <!-- Верхний ряд: Актор, app, ОС Windows -->
  <rect x="40" y="88" width="236" height="64" rx="6" fill="#f8fafc" stroke="#475569" stroke-width="1.4"/>
  <text x="158" y="109" text-anchor="middle" font-size="11.5" font-style="italic" fill="#475569">«актор»</text>
  <text x="158" y="129" text-anchor="middle" font-size="14" font-weight="700" fill="#0f172a">Оператор смены</text>
  <text x="158" y="144" text-anchor="middle" font-size="11" fill="#64748b">клавиатура, мышь, экран ≥1280×720</text>

  <rect x="336" y="88" width="336" height="64" rx="6" fill="#eff6ff" stroke="#1d4ed8" stroke-width="1.8"/>
  <text x="504" y="109" text-anchor="middle" font-size="11.5" font-style="italic" fill="#1d4ed8">«executable» app (ParkUchet.exe)</text>
  <text x="504" y="129" text-anchor="middle" font-size="13.5" font-weight="700" fill="#0f172a">Точка входа wWinMain</text>
  <text x="504" y="144" text-anchor="middle" font-size="11" fill="#334155">композиция слоёв, SingleInstanceGuard</text>

  <rect x="742" y="88" width="374" height="64" rx="6" fill="#f8fafc" stroke="#475569" stroke-width="1.4"/>
  <text x="929" y="109" text-anchor="middle" font-size="11.5" font-style="italic" fill="#475569">«окружение» ОС Windows 10/11 (x64)</text>
  <text x="929" y="129" text-anchor="middle" font-size="13.5" font-weight="700" fill="#0f172a">Файловая система и подсистема печати</text>
  <text x="929" y="144" text-anchor="middle" font-size="11" fill="#64748b">%LOCALAPPDATA%\\ParkUchet\\parkuchet.db (.bak), CSV, PrintDlgW</text>

  <!-- Слой UI -->
  <rect x="40" y="206" width="356" height="202" rx="8" fill="#f0f9ff" stroke="#0284c7" stroke-width="1.8"/>
  <text x="58" y="230" font-size="11.8" font-style="italic" fill="#0369a1">«static lib» parkuchet_ui (WinAPI + Common Controls v6)</text>
  <text x="58" y="250" font-size="14.5" font-weight="700" fill="#0f172a">Слой пользовательского интерфейса</text>

  <rect x="58" y="264" width="154" height="56" rx="5" fill="#ffffff" stroke="#0284c7" stroke-width="1.2"/>
  <text x="135" y="286" text-anchor="middle" font-size="12.5" font-weight="700" fill="#0f172a">MainWindow</text>
  <text x="135" y="305" text-anchor="middle" font-size="11" fill="#475569">въезд, фильтр, сводка</text>

  <rect x="224" y="264" width="154" height="56" rx="5" fill="#ffffff" stroke="#0284c7" stroke-width="1.2"/>
  <text x="301" y="286" text-anchor="middle" font-size="12.5" font-weight="700" fill="#0f172a">ExitDialog</text>
  <text x="301" y="305" text-anchor="middle" font-size="11" fill="#475569">выезд, тариф и оплата</text>

  <rect x="58" y="332" width="154" height="58" rx="5" fill="#ffffff" stroke="#0284c7" stroke-width="1.2"/>
  <text x="135" y="352" text-anchor="middle" font-size="12.5" font-weight="700" fill="#0f172a">HistoryWindow</text>
  <text x="135" y="368" text-anchor="middle" font-size="10.5" fill="#475569">LVS_OWNERDATA, CSV/печать</text>
  <text x="135" y="382" text-anchor="middle" font-size="10" font-weight="600" fill="#0369a1">junior: F14</text>

  <rect x="224" y="332" width="154" height="58" rx="5" fill="#ffffff" stroke="#0284c7" stroke-width="1.2"/>
  <text x="301" y="352" text-anchor="middle" font-size="12.5" font-weight="700" fill="#0f172a">SettingsDialog</text>
  <text x="301" y="368" text-anchor="middle" font-size="10.5" fill="#475569">тариф, ночь, потолок</text>
  <text x="301" y="382" text-anchor="middle" font-size="10" font-weight="600" fill="#0369a1">junior: F09 (+F07 фильтр)</text>

  <!-- Слой CORE -->
  <rect x="448" y="198" width="644" height="216" rx="8" fill="#f0fdf4" stroke="#15803d" stroke-width="2" stroke-dasharray="7,4"/>
  <text x="466" y="222" font-size="11.8" font-style="italic" fill="#166534">«static lib» parkuchet_core — чистый C++17, БЕЗ &lt;windows.h&gt; (ADR-0001, ADR-0005)</text>
  <text x="466" y="242" font-size="14.5" font-weight="700" fill="#0f172a">Изолированное ядро бизнес-логики</text>

  <rect x="466" y="256" width="196" height="72" rx="5" fill="#ffffff" stroke="#15803d" stroke-width="1.4"/>
  <text x="564" y="278" text-anchor="middle" font-size="13" font-weight="700" fill="#0f172a">ParkingService</text>
  <text x="564" y="295" text-anchor="middle" font-size="11" fill="#334155">фасад домена, валидация,</text>
  <text x="564" y="311" text-anchor="middle" font-size="11" fill="#334155">дубликаты, вместимость</text>

  <rect x="678" y="256" width="196" height="72" rx="5" fill="#ffffff" stroke="#15803d" stroke-width="1.4"/>
  <text x="776" y="278" text-anchor="middle" font-size="13" font-weight="700" fill="#0f172a">TariffCalculator</text>
  <text x="776" y="295" text-anchor="middle" font-size="11" fill="#334155">ITariffCalculator, int64_t коп.,</text>
  <text x="776" y="311" text-anchor="middle" font-size="11" fill="#334155">день/ночь 22–06, сут. потолок</text>

  <rect x="890" y="256" width="186" height="72" rx="5" fill="#ffffff" stroke="#15803d" stroke-width="1.4"/>
  <text x="983" y="278" text-anchor="middle" font-size="13" font-weight="700" fill="#0f172a">ReportExporter</text>
  <text x="983" y="295" text-anchor="middle" font-size="11" fill="#334155">CSV (UTF-8 + BOM, «;»),</text>
  <text x="983" y="311" text-anchor="middle" font-size="11" fill="#334155">текст сменного отчёта</text>

  <rect x="466" y="340" width="268" height="58" rx="5" fill="#ffffff" stroke="#15803d" stroke-width="1.2"/>
  <text x="600" y="362" text-anchor="middle" font-size="12.5" font-weight="700" fill="#0f172a">Модель данных и CRC32</text>
  <text x="600" y="381" text-anchor="middle" font-size="11" fill="#475569">Session, HistoryRecord, TariffSnapshot, Settings</text>

  <rect x="752" y="340" width="154" height="58" rx="5" fill="#ecfdf5" stroke="#15803d" stroke-width="1.5"/>
  <text x="829" y="360" text-anchor="middle" font-size="11" font-style="italic" fill="#166534">«interface»</text>
  <text x="829" y="381" text-anchor="middle" font-size="13" font-weight="700" fill="#0f172a">IStorage</text>

  <rect x="922" y="340" width="154" height="58" rx="5" fill="#ecfdf5" stroke="#15803d" stroke-width="1.5"/>
  <text x="999" y="360" text-anchor="middle" font-size="11" font-style="italic" fill="#166534">«interface»</text>
  <text x="999" y="381" text-anchor="middle" font-size="13" font-weight="700" fill="#0f172a">IClock</text>

  <!-- Слой TESTS (снизу слева, достаточно широкий, чтобы текст не вылезал!) -->
  <rect x="40" y="484" width="526" height="126" rx="8" fill="#fefce8" stroke="#b45309" stroke-width="1.8"/>
  <text x="58" y="508" font-size="11.8" font-style="italic" fill="#92400e">«executable» tests (ParkUchet.Tests.exe — без зависимости от ui)</text>
  <text x="58" y="528" font-size="14" font-weight="700" fill="#0f172a">Автоматические модульные и интеграционные тесты</text>
  <text x="58" y="551" font-size="11.2" fill="#334155">• test_tariff.cpp — 7 примеров REQ-FUNC-007 + 4 ночных/суточных REQ-FUNC-015</text>
  <text x="58" y="571" font-size="11.2" fill="#334155">• test_service.cpp — FakeClock + InMemoryStorage (вместимость, дубли, append-only)</text>
  <text x="58" y="591" font-size="11.2" fill="#334155">• test_storage.cpp, test_export.cpp — ReplaceFileW, битый CRC32, 10k записей, CSV</text>

  <!-- Слой PLATFORM (снизу справа) -->
  <rect x="632" y="484" width="460" height="126" rx="8" fill="#fff7ed" stroke="#c2410c" stroke-width="1.8"/>
  <text x="650" y="508" font-size="11.8" font-style="italic" fill="#9a3412">«static lib» parkuchet_platform (WinAPI, ADR-0002)</text>
  <text x="650" y="528" font-size="14" font-weight="700" fill="#0f172a">Инфраструктурный слой хранения и времени</text>

  <rect x="650" y="542" width="258" height="52" rx="5" fill="#ffffff" stroke="#c2410c" stroke-width="1.3"/>
  <text x="779" y="563" text-anchor="middle" font-size="12.2" font-weight="700" fill="#0f172a">FileStorage : IStorage</text>
  <text x="779" y="581" text-anchor="middle" font-size="10.8" fill="#475569">UTF-8 + CRC32, FlushFileBuffers, ReplaceFileW</text>

  <rect x="920" y="542" width="156" height="52" rx="5" fill="#ffffff" stroke="#c2410c" stroke-width="1.3"/>
  <text x="998" y="563" text-anchor="middle" font-size="12.2" font-weight="700" fill="#0f172a">SystemClock : IClock</text>
  <text x="998" y="581" text-anchor="middle" font-size="10.8" fill="#475569">GetLocalTime (1 мин)</text>

  <!-- Стрелки БЕЗ единого пересечения -->
  <!-- Оператор -> ui -->
  <line x1="158" y1="152" x2="158" y2="204" stroke="#1e293b" stroke-width="1.6" marker-end="url(#arr)"/>
  <text x="166" y="182" font-size="11" fill="#334155">ввод/просмотр</text>

  <!-- app -> ui -->
  <path d="M 412 152 L 412 178 L 301 178 L 301 204" fill="none" stroke="#1e293b" stroke-width="1.5" marker-end="url(#arr)"/>
  <!-- app -> core -->
  <line x1="538" y1="152" x2="538" y2="196" stroke="#1e293b" stroke-width="1.5" marker-end="url(#arr)"/>
  <!-- app -> platform (аккуратно по свободному коридору x=422 и y=444, не касаясь core и ui) -->
  <path d="M 426 152 L 426 446 L 690 446 L 690 482" fill="none" stroke="#1e293b" stroke-width="1.4" stroke-dasharray="5,3" marker-end="url(#arr)"/>
  <text x="646" y="439" text-anchor="end" font-size="10.8" fill="#334155">композиция зависимостей</text>

  <!-- ui -> core (ParkingService) -->
  <line x1="396" y1="292" x2="464" y2="292" stroke="#1e293b" stroke-width="1.8" marker-end="url(#arr)"/>
  <text x="430" y="282" text-anchor="middle" font-size="10.5" font-weight="600" fill="#1e293b" stroke="#ffffff" stroke-width="3" paint-order="stroke">вызов</text>

  <!-- platform -> IStorage, IClock (реализация) -->
  <line x1="829" y1="484" x2="829" y2="400" stroke="#1e293b" stroke-width="1.6" stroke-dasharray="6,4" marker-end="url(#arrOpen)"/>
  <text x="837" y="446" font-size="11" font-style="italic" fill="#334155">«realizes»</text>
  <line x1="999" y1="484" x2="999" y2="400" stroke="#1e293b" stroke-width="1.6" stroke-dasharray="6,4" marker-end="url(#arrOpen)"/>
  <text x="1007" y="446" font-size="11" font-style="italic" fill="#334155">«realizes»</text>

  <!-- platform -> Windows FS (по свободному правому коридору x=1118 вверх прямо в Windows FS!) -->
  <path d="M 1092 544 L 1122 544 L 1122 174 L 930 174 L 930 154" fill="none" stroke="#c2410c" stroke-width="1.5" stroke-dasharray="5,3" marker-end="url(#arrOrange)"/>
  <text x="938" y="169" font-size="10.8" fill="#9a3412">запись диска / печать</text>

  <!-- tests -> core -->
  <path d="M 526 484 L 526 416" fill="none" stroke="#1e293b" stroke-width="1.6" marker-end="url(#arr)"/>
  <text x="534" y="466" font-size="10.8" fill="#334155">модульные</text>

  <!-- tests -> platform -->
  <line x1="566" y1="548" x2="630" y2="548" stroke="#1e293b" stroke-width="1.5" stroke-dasharray="5,3" marker-end="url(#arr)"/>
  <text x="598" y="538" text-anchor="middle" font-size="10.5" fill="#334155">интегр.</text>

  <!-- Подпись внизу -->
  <text x="40" y="646" font-size="11.5" fill="#475569">Примечание: сплошная стрелка — зависимость компиляции/вызова; пунктирная с пустым наконечником — реализация интерфейса; оранжевый пунктир — обращения к ОС Windows.</text>
</svg>`;
  return { width: W, height: H, svg: s };
}

// ============================================================ 2. Диаграмма состояний сессии

function buildStatesSvg() {
  const W = 1140;
  const H = 480;
  const s = `<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
  <defs>
    <marker id="arr" viewBox="0 0 12 12" refX="10" refY="6" markerWidth="9" markerHeight="9" orient="auto">
      <path d="M 1 1 L 10 6 L 1 11 z" fill="#1e293b"/>
    </marker>
  </defs>
  <style>
    text { font-family: "Segoe UI", Arial, sans-serif; }
  </style>
  <rect x="0" y="0" width="${W}" height="${H}" fill="#ffffff"/>
  <rect x="12" y="12" width="${W - 24}" height="${H - 24}" rx="6" fill="#ffffff" stroke="#334155" stroke-width="1.5"/>

  <text x="${W / 2}" y="44" text-anchor="middle" font-size="18" font-weight="700" fill="#0f172a">Жизненный цикл сессии стоянки — «ПаркУчёт» 1.0 (009-state)</text>
  <text x="${W / 2}" y="65" text-anchor="middle" font-size="12.5" fill="#475569">Все переходы, изменяющие постоянное состояние, фиксируются через атомарную запись FileStorage::saveAtomic</text>

  <!-- Начальное состояние -->
  <circle cx="56" cy="196" r="11" fill="#0f172a"/>
  <line x1="67" y1="196" x2="132" y2="196" stroke="#1e293b" stroke-width="1.8" marker-end="url(#arr)"/>
  <text x="99" y="148" text-anchor="middle" font-size="11" font-weight="600" fill="#0f172a">Въезд</text>
  <text x="99" y="164" text-anchor="middle" font-size="10.5" fill="#475569">[валидация,</text>
  <text x="99" y="178" text-anchor="middle" font-size="10.5" fill="#475569">мест &gt; 0,</text>
  <text x="99" y="216" text-anchor="middle" font-size="10.5" fill="#475569">нет дубля]</text>

  <!-- Состояние 1: На стоянке -->
  <rect x="136" y="120" width="238" height="150" rx="14" fill="#eff6ff" stroke="#1d4ed8" stroke-width="2"/>
  <text x="255" y="145" text-anchor="middle" font-size="14.5" font-weight="700" fill="#1e3a8a">На стоянке (ACTIVE)</text>
  <line x1="136" y1="156" x2="374" y2="156" stroke="#1d4ed8" stroke-width="1.2"/>
  <text x="150" y="177" font-size="11.3" fill="#0f172a">entry / создать Session, снять</text>
  <text x="150" y="194" font-size="11.3" fill="#0f172a">  TariffSnapshot, saveAtomic</text>
  <text x="150" y="216" font-size="11.3" fill="#334155">инвариант: занимает 1 место;</text>
  <text x="150" y="233" font-size="11.3" fill="#334155">видна в таблице и фильтре;</text>
  <text x="150" y="250" font-size="11.3" fill="#334155">смена настроек не меняет снимок</text>

  <!-- Переход 1 -> 2 -->
  <line x1="374" y1="186" x2="462" y2="186" stroke="#1e293b" stroke-width="1.8" marker-end="url(#arr)"/>
  <text x="418" y="160" text-anchor="middle" font-size="11" font-weight="600" fill="#0f172a">«Оформить</text>
  <text x="418" y="175" text-anchor="middle" font-size="11" font-weight="600" fill="#0f172a">выезд»</text>

  <!-- Состояние 2: Расчёт оплаты -->
  <rect x="466" y="120" width="242" height="150" rx="14" fill="#fefce8" stroke="#b45309" stroke-width="2"/>
  <text x="587" y="145" text-anchor="middle" font-size="14.5" font-weight="700" fill="#92400e">Расчёт оплаты (PREVIEW)</text>
  <line x1="466" y1="156" x2="708" y2="156" stroke="#b45309" stroke-width="1.2"/>
  <text x="480" y="177" font-size="11.3" fill="#0f172a">do / TariffCalculator::calculate</text>
  <text x="480" y="194" font-size="11.3" fill="#0f172a">  (льгота, день/ночь, сут. потолок)</text>
  <text x="480" y="216" font-size="11.3" fill="#334155">транзитное в памяти ExitDialog;</text>
  <text x="480" y="233" font-size="11.3" fill="#334155">возможна правка времени выезда</text>
  <text x="480" y="250" font-size="11.3" fill="#334155">с немедленным пересчётом суммы</text>

  <!-- Переход 2 -> 1 (Отмена) -->
  <path d="M 587 270 L 587 314 L 255 314 L 255 273" fill="none" stroke="#1e293b" stroke-width="1.6" stroke-dasharray="6,4" marker-end="url(#arr)"/>
  <text x="421" y="335" text-anchor="middle" font-size="11.5" fill="#334155">«Отмена» / ошибка времени или диска [состояние не меняется]</text>

  <!-- Переход 2 -> 3 (широкий зазор 120 px, ничего не касается!) -->
  <line x1="708" y1="196" x2="826" y2="196" stroke="#1e293b" stroke-width="1.8" marker-end="url(#arr)"/>
  <text x="767" y="158" text-anchor="middle" font-size="11" font-weight="600" fill="#0f172a">«Подтвердить</text>
  <text x="767" y="173" text-anchor="middle" font-size="11" font-weight="600" fill="#0f172a">оплату»</text>
  <text x="767" y="189" text-anchor="middle" font-size="10.5" fill="#15803d">[saveAtomic OK]</text>

  <!-- Состояние 3: Завершена -->
  <rect x="830" y="120" width="224" height="150" rx="14" fill="#f0fdf4" stroke="#15803d" stroke-width="2"/>
  <text x="942" y="145" text-anchor="middle" font-size="14.5" font-weight="700" fill="#14532d">Завершена (HISTORY)</text>
  <line x1="830" y1="156" x2="1054" y2="156" stroke="#15803d" stroke-width="1.2"/>
  <text x="844" y="177" font-size="11.3" fill="#0f172a">entry / перенос в HISTORY,</text>
  <text x="844" y="194" font-size="11.3" fill="#0f172a">  free_spots++, обнов. сводки</text>
  <text x="844" y="216" font-size="11.3" fill="#334155">режим append-only (ADR-0003):</text>
  <text x="844" y="233" font-size="11.3" fill="#334155">правка и удаление запрещены;</text>
  <text x="844" y="250" font-size="11.3" fill="#334155">доступна для CSV и печати</text>

  <!-- Конечное состояние -->
  <line x1="1054" y1="196" x2="1081" y2="196" stroke="#1e293b" stroke-width="1.8" marker-end="url(#arr)"/>
  <circle cx="1097" cy="196" r="12" fill="#ffffff" stroke="#0f172a" stroke-width="2"/>
  <circle cx="1097" cy="196" r="6.5" fill="#0f172a"/>

  <!-- Блок примечаний внизу -->
  <rect x="44" y="362" width="1052" height="86" rx="6" fill="#f8fafc" stroke="#cbd5e1" stroke-width="1.2"/>
  <text x="62" y="386" font-size="12.5" font-weight="700" fill="#0f172a">Гарантии целостности переходов:</text>
  <text x="62" y="408" font-size="12" fill="#334155">1. Сбой питания или ошибка диска на этапе saveAtomic не изменяют файл parkuchet.db — на диске остаётся предыдущая валидная версия с CRC32 (ADR-0002).</text>
  <text x="62" y="429" font-size="12" fill="#334155">2. Из состояния «Завершена (HISTORY)» нет исходящих переходов: неизменяемость истории обеспечена отсутствием методов изменения/удаления в ParkingService (ADR-0003).</text>
</svg>`;
  return { width: W, height: H, svg: s };
}

// ============================================================ 3. Диаграммы Ганта

function buildGanttSvg(plan, opts) {
  const { title, subtitle, maxWeeks, showJuniorSection = false } = opts;
  const W = 1220;
  const LEFT_W = 415;
  const RIGHT_PAD = 42;
  const CHART_X = LEFT_W;
  const CHART_W = W - LEFT_W - RIGHT_PAD;
  const ROW_H = 34;
  const TOP_H = 126; // Заголовок + подзаголовок + шапка итераций + строка дат

  // Подготовка строк (в v3 добавим заголовки групп)
  const rows = [];
  if (showJuniorSection) {
    rows.push({ kind: "section", label: "Основной разработчик (Кузьминчук М. Ю., 30 ч/нед, 30 BYN/ч)" });
    for (const t of plan.tasks.filter((x) => x.role !== "junior")) rows.push({ kind: "task", task: t });
    rows.push({ kind: "section", label: "Junior-разработчик (с I3 07.12, 20 ч/нед, 12 BYN/ч, коэф. 1,5)" });
    for (const t of plan.tasks.filter((x) => x.role === "junior")) rows.push({ kind: "task", task: t });
  } else {
    for (const t of plan.tasks) rows.push({ kind: "task", task: t });
  }

  const bodyH = rows.reduce((acc, r) => acc + (r.kind === "section" ? 28 : ROW_H), 0);
  const LEGEND_H = 74;
  const H = TOP_H + bodyH + LEGEND_H + 16;

  const xOf = (w) => CHART_X + (w / maxWeeks) * CHART_W;

  let out = `<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
  <style>
    text { font-family: "Segoe UI", Arial, sans-serif; }
  </style>
  <rect x="0" y="0" width="${W}" height="${H}" fill="#ffffff"/>
  <rect x="10" y="10" width="${W - 20}" height="${H - 20}" rx="6" fill="#ffffff" stroke="#334155" stroke-width="1.4"/>

  <!-- Заголовок -->
  <text x="28" y="38" font-size="17.5" font-weight="700" fill="#0f172a">${esc(title)}</text>
  <text x="28" y="58" font-size="12.5" fill="#475569">${esc(subtitle)}</text>
`;

  // Полосы итераций
  const iterCount = Math.ceil(maxWeeks);
  for (let i = 0; i < iterCount; i++) {
    const x1 = xOf(i);
    const x2 = xOf(Math.min(i + 1, maxWeeks));
    const isOver = i >= DEADLINE_WEEK;
    const bg = isOver ? "#fef2f2" : i % 2 === 0 ? "#f8fafc" : "#ffffff";
    out += `<rect x="${x1}" y="${TOP_H - 48}" width="${x2 - x1}" height="${bodyH + 48}" fill="${bg}"/>`;
    out += `<line x1="${x1}" y1="${TOP_H - 48}" x2="${x1}" y2="${TOP_H + bodyH}" stroke="#cbd5e1" stroke-width="1"/>`;

    const it = ITER_LABELS[i];
    if (it) {
      const cx = (x1 + x2) / 2;
      out += `<text x="${cx}" y="${TOP_H - 28}" text-anchor="middle" font-size="13" font-weight="700" fill="${isOver ? "#b91c1c" : "#1e293b"}">${it.code}</text>`;
      out += `<text x="${cx}" y="${TOP_H - 12}" text-anchor="middle" font-size="10.5" fill="${isOver ? "#b91c1c" : "#64748b"}">${it.start}–${it.end}</text>`;
    }
  }
  out += `<line x1="${xOf(maxWeeks)}" y1="${TOP_H - 48}" x2="${xOf(maxWeeks)}" y2="${TOP_H + bodyH}" stroke="#cbd5e1" stroke-width="1"/>`;

  // Шапка слева и горизонтальные разделители шапки
  out += `<rect x="11" y="${TOP_H - 48}" width="${LEFT_W - 11}" height="48" fill="#f1f5f9"/>`;
  out += `<text x="28" y="${TOP_H - 20}" font-size="12.5" font-weight="700" fill="#1e293b">Фича / задача (приоритет)</text>`;
  out += `<line x1="10" y1="${TOP_H - 48}" x2="${W - 10}" y2="${TOP_H - 48}" stroke="#94a3b8" stroke-width="1.2"/>`;
  out += `<line x1="10" y1="${TOP_H}" x2="${W - 10}" y2="${TOP_H}" stroke="#64748b" stroke-width="1.3"/>`;

  // Красная линия дедлайна (рисуем ДО баров, чтобы бары и их подписи были идеально читаемы!)
  const dx = xOf(DEADLINE_WEEK);
  out += `<line x1="${dx.toFixed(1)}" y1="${TOP_H - 48}" x2="${dx.toFixed(1)}" y2="${TOP_H + bodyH}" stroke="#dc2626" stroke-width="2.2" stroke-dasharray="6,4"/>`;
  const pillW = 132;
  const pillX = Math.min(W - pillW - 18, Math.max(CHART_X + 4, dx - pillW / 2));
  out += `<rect x="${pillX.toFixed(1)}" y="${TOP_H - 72}" width="${pillW}" height="20" rx="10" fill="#dc2626"/>`;
  out += `<text x="${(pillX + pillW / 2).toFixed(1)}" y="${TOP_H - 58}" text-anchor="middle" font-size="10.8" font-weight="700" fill="#ffffff">Дедлайн 25.12</text>`;

  // Строки задач
  let y = TOP_H;
  for (const row of rows) {
    if (row.kind === "section") {
      out += `<rect x="11" y="${y}" width="${W - 22}" height="28" fill="#e2e8f0" fill-opacity="0.72"/>`;
      out += `<text x="26" y="${y + 18.5}" font-size="12" font-weight="700" fill="#0f172a">${esc(row.label)}</text>`;
      out += `<line x1="10" y1="${y + 28}" x2="${W - 10}" y2="${y + 28}" stroke="#cbd5e1" stroke-width="1"/>`;
      y += 28;
      continue;
    }

    const t = row.task;
    out += `<line x1="10" y1="${y + ROW_H}" x2="${W - 10}" y2="${y + ROW_H}" stroke="#e2e8f0" stroke-width="1"/>`;

    const pTag = t.role === "mentor" ? "онборд." : `P${t.prio}`;
    out += `<text x="24" y="${y + 21}" font-size="12" font-weight="700" fill="#0f172a">${esc(t.id)}</text>`;
    out += `<text x="80" y="${y + 21}" font-size="11.8" fill="#1e293b">${esc(t.title)}</text>`;
    out += `<text x="${LEFT_W - 12}" y="${y + 21}" text-anchor="end" font-size="10.8" font-weight="600" fill="#64748b">${esc(pTag)}</text>`;

    // Полоса Ганта
    const bx = xOf(t.start);
    const bw = Math.max(8, xOf(t.end) - bx);
    const by = y + 6;
    const bh = ROW_H - 12;
    const col = prioColor(t);

    out += `<rect x="${bx.toFixed(1)}" y="${by}" width="${bw.toFixed(1)}" height="${bh}" rx="4" fill="${col.fill}" stroke="${col.stroke}" stroke-width="1.1"/>`;

    const hourLabel = t.role === "junior" ? `${t.hours} ч (${t.baseHours}×1,5)` : `${t.hours} ч`;
    const minInsideW = t.role === "junior" ? 76 : 42;
    if (bw >= minInsideW) {
      out += `<text x="${(bx + bw / 2).toFixed(1)}" y="${by + 15.5}" text-anchor="middle" font-size="11" font-weight="700" fill="#ffffff">${esc(hourLabel)}</text>`;
    } else {
      const nearDeadline = Math.abs(t.end - DEADLINE_WEEK) < 0.25 && t.end <= DEADLINE_WEEK + 0.05;
      if (nearDeadline) {
        out += `<text x="${(bx - 6).toFixed(1)}" y="${by + 15.5}" text-anchor="end" font-size="11" font-weight="700" fill="#0f172a" stroke="#ffffff" stroke-width="3" paint-order="stroke">${esc(hourLabel)}</text>`;
      } else {
        out += `<text x="${(bx + bw + 6).toFixed(1)}" y="${by + 15.5}" font-size="11" font-weight="700" fill="#0f172a" stroke="#ffffff" stroke-width="3" paint-order="stroke">${esc(hourLabel)}</text>`;
      }
    }

    y += ROW_H;
  }

  // Подписи дат на оси X под таблицей
  for (let i = 0; i <= Math.min(iterCount, TICK_DATES.length - 1); i++) {
    const tx = xOf(i);
    const lbl = i === 5 && maxWeeks <= 5.01 ? "25.12" : TICK_DATES[i];
    out += `<text x="${tx.toFixed(1)}" y="${TOP_H + bodyH + 16}" text-anchor="middle" font-size="10.5" fill="${i === 5 ? "#b91c1c" : "#475569"}" font-weight="${i === 5 ? "700" : "400"}">${lbl}</text>`;
  }

  // Легенда и итоговая строка
  const ly = TOP_H + bodyH + 40;
  const legendItems = [
    { color: "#1d4ed8", text: "P10 критич." },
    { color: "#0f766e", text: "P20 высок." },
    { color: "#d97706", text: "P30 средн." },
    { color: "#64748b", text: "P40–P50 низк./опц." },
  ];
  if (showJuniorSection) {
    legendItems.push({ color: "#7c3aed", text: "Ввод junior (MENTOR)" });
    legendItems.push({ color: "#0284c7", text: "Задачи junior (×1,5)" });
  }
  let lx = 26;
  for (const item of legendItems) {
    out += `<rect x="${lx}" y="${ly - 10}" width="14" height="12" rx="3" fill="${item.color}"/>`;
    out += `<text x="${lx + 20}" y="${ly}" font-size="11.5" fill="#334155">${esc(item.text)}</text>`;
    lx += item.text.length * 6.8 + 38;
  }

  const totalText =
    plan.juniorHours > 0
      ? `Итого: ${plan.leadHours} ч (основной) + ${plan.juniorHours} ч (junior) | Релиз: ${plan.release} | Стоимость: ${plan.cost.toLocaleString("ru-RU")} BYN`
      : `Итого: ${plan.leadHours} ч (${String(plan.totalWeeks).replace(".", ",")} нед) | Релиз: ${plan.release} | Стоимость: ${plan.cost.toLocaleString("ru-RU")} BYN`;

  out += `<text x="26" y="${ly + 24}" font-size="12.5" font-weight="700" fill="${plan.totalWeeks > DEADLINE_WEEK ? "#b91c1c" : "#0f172a"}">${esc(totalText)}</text>`;
  out += `</svg>`;

  return { width: W, height: H, svg: out };
}

// ============================================================ Рендеринг SVG -> PNG через Edge

function findBrowser() {
  const candidates = [
    "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",
    "C:\\Program Files\\Microsoft\\Edge\\Application\\msedge.exe",
    "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
    "C:\\Program Files (x86)\\Google\\Chrome\\Application\\chrome.exe",
  ];
  for (const c of candidates) {
    if (fs.existsSync(c)) return c;
  }
  throw new Error("Не найден Microsoft Edge или Google Chrome для рендеринга PNG.");
}

function renderSvgToPng(browser, svgText, width, height, outPngPath, scale = 2) {
  const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), "sddplan-"));
  const svgFile = path.join(tmpDir, "diagram.svg");
  const profDir = path.join(tmpDir, "prof");
  fs.writeFileSync(svgFile, svgText, "utf8");
  const fileUrl = "file:///" + svgFile.replace(/\\/g, "/");
  try {
    execFileSync(
      browser,
      [
        "--headless=new",
        "--disable-gpu",
        "--hide-scrollbars",
        `--force-device-scale-factor=${scale}`,
        "--default-background-color=FFFFFFFF",
        `--user-data-dir=${profDir}`,
        `--window-size=${Math.ceil(width)},${Math.ceil(height)}`,
        `--screenshot=${outPngPath}`,
        fileUrl,
      ],
      { stdio: "ignore", timeout: 60000 }
    );
  } finally {
    fs.rmSync(tmpDir, { recursive: true, force: true });
  }
}

const browser = findBrowser();

const diagrams = [
  ["sdd-components.png", buildComponentsSvg()],
  ["sdd-session-states.png", buildStatesSvg()],
  [
    "plan-v1.png",
    buildGanttSvg(planV1, {
      title: "План реализации v1 (исходный) — «ПаркУчёт» 1.0",
      subtitle: "1 разработчик (30 ч/нед, 30 BYN/ч) • 12 фич F01–F12 • 148 ч • релиз 25.12.2026 • 4 440 BYN",
      maxWeeks: 5.0,
    }),
  ],
  [
    "plan-v2.png",
    buildGanttSvg(planV2, {
      title: "План реализации v2 (после 1-го раунда согласования)",
      subtitle: "F10 поднята (P20, I4), F09 снижена (P30, I5), F12 упрощена до 6 ч (P50) • 144 ч • релиз 25.12.2026 • 4 320 BYN",
      maxWeeks: 5.0,
    }),
  ],
  [
    "plan-r2-shift.png",
    buildGanttSvg(planR2Shift, {
      title: "Вариант 2-го раунда со сдвигом срока (отклонён заказчиком)",
      subtitle: "F12 перенесена в v1.1 (−6 ч), добавлены F13 (+18 ч) и F14 (+10 ч) • 166 ч • релиз 01.01.2027 (+1 нед) • 4 980 BYN",
      maxWeeks: 6.0,
    }),
  ],
  [
    "plan-v3.png",
    buildGanttSvg(planV3, {
      title: "Согласованный план реализации v3 (подключение junior с итерации I3)",
      subtitle: "Основной: 148 ч × 30 = 4 440 BYN • Junior: 36 ч × 12 = 432 BYN • релиз 25.12.2026 (в срок) • всего 4 872 BYN",
      maxWeeks: 5.0,
      showJuniorSection: true,
    }),
  ],
];

for (const [fileName, d] of diagrams) {
  const outPath = path.join(IMAGES_DIR, fileName);
  renderSvgToPng(browser, d.svg, d.width, d.height, outPath, 2);
  console.log(`OK: ${fileName} (${d.width}x${d.height} @2x)`);
}

console.log("\n=== Сводка расчётов ===");
for (const p of [planV1, planV2, planR2Shift, planV3]) {
  console.log(
    `${p.name.padEnd(9)} | lead=${p.leadHours}ч junior=${p.juniorHours}ч | weeks=${p.totalWeeks} | release=${p.release} | cost=${p.cost} BYN`
  );
}
