#!/usr/bin/env node
/**
 * Генератор PNG-диаграмм и макетов GUI системы «ПаркУчёт» из моделей SysML v2.
 *
 * Исходные модели:
 *   srs/sysml/usecases.sysml     -> srs/images/usecases.png
 *   srs/sysml/requirements.sysml -> srs/images/requirements.png
 *   srs/sysml/Mockups.sysml      -> srs/images/mockup-01-main.png ... mockup-04-settings.png
 *
 * Запуск из корня репозитория:
 *   node srs/tools/sysml2png.mjs
 *
 * Не требует внешних npm-пакетов: разбирает текстовую нотацию SysML v2,
 * формирует векторные SVG и преобразует их в PNG через встроенный Microsoft Edge.
 */

import fs from "node:fs";
import path from "node:path";
import os from "node:os";
import { execFileSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const SRS_DIR = path.resolve(__dirname, "..");
const SYSML_DIR = path.join(SRS_DIR, "sysml");
const IMAGES_DIR = path.join(SRS_DIR, "images");

// ============================================================ Разбор SysML v2

const TOKEN_RE = /(\/\*[\s\S]*?\*\/|\/\/[^\n]*)|("(?:[^"\\]|\\.)*")|('(?:[^'\\]|\\.)*')|(:>>|:>|[{};=(),:<>])|([\w.\u0400-\u04FF]+(?:::[\w.\u0400-\u04FF]+)*)/g;

function unquote(s) {
  return s.slice(1, -1).replace(/\\"/g, '"').replace(/\\'/g, "'");
}

class Node {
  constructor(header = []) {
    this.header = header; // array of {kind, value}
    this.children = [];
  }
  get words() {
    return this.header.map((t) => t.value);
  }
  get keyword() {
    return this.words[0] || "";
  }
  get name() {
    const w = this.words;
    if (w[0] === "use" && w[1] === "case" && w[2] === "def") return w[3] || "";
    if (w[0] === "part" && w[1] === "def") return w[2] || "";
    if (w[0] === "requirement" && w[1] === "<") return w[4] || "";
    return w.length > 1 && !["def", ":", ":>>", "<"].includes(w[1]) ? w[1] : "";
  }
  get shortId() {
    const w = this.words;
    const idx = w.indexOf("<");
    if (idx !== -1 && idx + 1 < w.length) {
      const tok = this.header[idx + 1];
      return tok.kind === "single" ? unquote(tok.value) : tok.value;
    }
    return "";
  }
  get type() {
    const w = this.words;
    const idx = w.indexOf(":");
    if (idx !== -1 && idx + 1 < w.length) {
      return w[idx + 1].split("::").pop();
    }
    return "";
  }
  get doc() {
    for (const c of this.children) {
      if (c.keyword === "doc") {
        const raw = c.header
          .filter((t) => t.kind === "comment")
          .map((t) => t.value.replace(/^\/\*|\*\/$/g, "").replace(/^\s*\*\s?/gm, "").trim())
          .join(" ");
        return raw.replace(/\s+/g, " ").trim();
      }
    }
    return "";
  }
  parts() {
    return this.children.filter((c) => c.keyword === "part" && c.words[1] !== "def");
  }
  attrs() {
    const res = {};
    for (const c of this.children) {
      const w = c.words;
      if (c.keyword !== "attribute" || !w.includes(":>>") || !w.includes("=")) continue;
      const key = w[w.indexOf(":>>") + 1];
      const eqIdx = w.indexOf("=");
      const raw = c.header.slice(eqIdx + 1);
      const isList = raw.some((t) => t.value === "(");
      const vals = raw
        .filter((t) => !["(", ")", ","].includes(t.value))
        .map((t) => (t.kind === "string" ? unquote(t.value) : t.value.split("::").pop()));
      res[key] = isList ? vals : vals[0] ?? "";
    }
    return res;
  }
}

function parseSysML(text) {
  const root = new Node([]);
  const stack = [root];
  let header = [];
  for (const m of text.matchAll(TOKEN_RE)) {
    const [, comment, str, single, sym, word] = m;
    if (comment) {
      // preserve doc comments right after `doc` keyword
      if (header.length > 0 && header[header.length - 1].value === "doc") {
        header.push({ kind: "comment", value: comment });
        stack[stack.length - 1].children.push(new Node(header));
        header = [];
      }
      continue;
    }
    const kind = str ? "string" : single ? "single" : sym ? "symbol" : "word";
    const value = str || single || sym || word;
    if (value === "{") {
      const node = new Node(header);
      stack[stack.length - 1].children.push(node);
      stack.push(node);
      header = [];
    } else if (value === "}") {
      if (header.length) stack[stack.length - 1].children.push(new Node(header));
      stack.pop();
      header = [];
    } else if (value === ";") {
      if (header.length) stack[stack.length - 1].children.push(new Node(header));
      header = [];
    } else {
      header.push({ kind, value });
    }
  }
  return root;
}

function* walk(node) {
  yield node;
  for (const c of node.children) yield* walk(c);
}

// ============================================================ SVG утилиты

function esc(s) {
  return String(s ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

// Примерная ширина строки в пикселях для Segoe UI (достаточно точно для раскладки)
function textWidth(str, size = 14, bold = false) {
  let w = 0;
  for (const ch of String(str)) {
    if ("ilI1.,:;|! ".includes(ch)) w += 0.34;
    else if ("mwMWЖШЩЮФД".includes(ch)) w += 0.84;
    else if (ch >= "А" && ch <= "Я" || ch >= "A" && ch <= "Z") w += 0.67;
    else if (ch === "—" || ch === "–") w += 0.72;
    else w += 0.56;
  }
  return w * size * (bold ? 1.06 : 1.0);
}

function wrapText(text, maxWidth, fontSize = 13) {
  const words = String(text).split(/\s+/);
  const lines = [];
  let cur = "";
  for (const word of words) {
    const test = cur ? `${cur} ${word}` : word;
    if (cur && textWidth(test, fontSize) > maxWidth) {
      lines.push(cur);
      cur = word;
    } else {
      cur = test;
    }
  }
  if (cur) lines.push(cur);
  return lines;
}

function fitText(text, maxWidth, fontSize = 14, bold = false) {
  let s = String(text ?? "");
  if (textWidth(s, fontSize, bold) <= maxWidth) return s;
  while (s.length > 1 && textWidth(s + "…", fontSize, bold) > maxWidth) {
    s = s.slice(0, -1);
  }
  return s + "…";
}

function svgFrame(w, h, tabText, innerSvg) {
  const tabW = Math.max(220, Math.ceil(textWidth(tabText, 14, true) + 34));
  const tabH = 30;
  return `<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}">
  <defs>
    <filter id="cardShadow" x="-4%" y="-6%" width="108%" height="118%">
      <feDropShadow dx="0" dy="2" stdDeviation="3" flood-color="#0f172a" flood-opacity="0.08"/>
    </filter>
    <marker id="openArrow" viewBox="0 0 12 12" refX="10" refY="6" markerWidth="9" markerHeight="9" orient="auto-start-reverse">
      <path d="M 1 1 L 10 6 L 1 11" fill="none" stroke="#1f2933" stroke-width="1.5"/>
    </marker>
    <marker id="openArrowBlue" viewBox="0 0 12 12" refX="10" refY="6" markerWidth="9" markerHeight="9" orient="auto-start-reverse">
      <path d="M 1 1 L 10 6 L 1 11" fill="none" stroke="#334155" stroke-width="1.5"/>
    </marker>
  </defs>
  <style>
    text { font-family: "Segoe UI", Arial, sans-serif; }
  </style>
  <rect x="0" y="0" width="${w}" height="${h}" fill="#ffffff"/>
  <rect x="8" y="8" width="${w - 16}" height="${h - 16}" fill="#ffffff" stroke="#334155" stroke-width="1.5"/>
  <polygon points="8,8 ${8 + tabW},8 ${8 + tabW},${8 + tabH - 10} ${8 + tabW - 10},${8 + tabH} 8,${8 + tabH}" fill="#f8fafc" stroke="#334155" stroke-width="1.5"/>
  <text x="18" y="28" font-size="13.5" font-weight="600" fill="#1f2933">${esc(tabText)}</text>
  ${innerSvg}
</svg>`;
}

// ============================================================ 1. Диаграмма Use Cases

function buildUseCasesSvg(model) {
  const ucs = {};
  for (const n of walk(model)) {
    if (n.keyword === "use" && n.words[1] === "case" && n.words[2] === "def") {
      const doc = n.doc;
      const m = doc.match(/^(UC-\d+)\.\s*(.+?)\.?$/);
      const code = m ? m[1] : n.name;
      const includes = n.children
        .filter((c) => c.words[0] === "include" && c.words[1] === "use" && c.words[2] === "case")
        .map((c) => c.type);
      ucs[n.name] = { name: n.name, code, doc, includes };
    }
  }

  const labels = {
    ViewParkingStatus: ["Просмотр свободных мест", "и списка автомобилей"],
    RegisterEntry: ["Регистрация въезда", "автомобиля"],
    ProcessExit: ["Оформление выезда", "автомобиля"],
    CalculateFee: ["Расчёт стоимости", "стоянки по тарифу"],
    ViewHistory: ["Просмотр истории", "завершённых стоянок"],
    ConfigureTariff: ["Настройка тарифа", "(ставка и льготный период)"],
    ConfigureCapacity: ["Настройка вместимости", "автостоянки"],
  };

  const W = 1140;
  const H = 710;
  const sysX = 240, sysY = 56, sysW = 870, sysH = 626;
  const actorX = 115, actorY = 335;

  const pos = {
    ViewParkingStatus: { cx: 475, cy: 132, rx: 162, ry: 37 },
    RegisterEntry:     { cx: 475, cy: 238, rx: 162, ry: 37 },
    ProcessExit:       { cx: 475, cy: 344, rx: 162, ry: 37 },
    CalculateFee:      { cx: 885, cy: 344, rx: 162, ry: 37 },
    ViewHistory:       { cx: 475, cy: 448, rx: 162, ry: 37 },
    ConfigureTariff:   { cx: 475, cy: 544, rx: 162, ry: 37 },
    ConfigureCapacity: { cx: 475, cy: 634, rx: 162, ry: 37 },
  };

  let out = "";

  // Subject boundary
  out += `<rect x="${sysX}" y="${sysY}" width="${sysW}" height="${sysH}" fill="#ffffff" stroke="#1f2933" stroke-width="1.6"/>`;
  out += `<text x="${sysX + sysW / 2}" y="${sysY + 26}" text-anchor="middle" font-size="14.5" font-weight="700" fill="#1f2933">«subject» system : ParkUchetSystem</text>`;

  // Stick figure actor
  const ax = actorX, ay = actorY;
  out += `<g stroke="#1f2933" stroke-width="2" fill="none">
    <circle cx="${ax}" cy="${ay - 44}" r="14" fill="#ffffff"/>
    <line x1="${ax}" y1="${ay - 30}" x2="${ax}" y2="${ay + 12}"/>
    <line x1="${ax - 24}" y1="${ay - 16}" x2="${ax + 24}" y2="${ay - 16}"/>
    <line x1="${ax}" y1="${ay + 12}" x2="${ax - 20}" y2="${ay + 46}"/>
    <line x1="${ax}" y1="${ay + 12}" x2="${ax + 20}" y2="${ay + 46}"/>
  </g>
  <text x="${ax}" y="${ay + 68}" text-anchor="middle" font-size="12.5" font-style="italic" fill="#475569">«actor»</text>
  <text x="${ax}" y="${ay + 88}" text-anchor="middle" font-size="15" font-weight="700" fill="#1f2933">Оператор</text>`;

  // Associations from actor to primary use cases
  const directUCs = [
    "ViewParkingStatus",
    "RegisterEntry",
    "ProcessExit",
    "ViewHistory",
    "ConfigureTariff",
    "ConfigureCapacity",
  ];
  for (const key of directUCs) {
    const p = pos[key];
    out += `<line x1="${ax + 28}" y1="${ay - 8}" x2="${p.cx - p.rx}" y2="${p.cy}" stroke="#334155" stroke-width="1.35"/>`;
  }

  // Include arrows parsed from usecases.sysml
  for (const uc of Object.values(ucs)) {
    for (const target of uc.includes) {
      const a = pos[uc.name];
      const b = pos[target];
      if (!a || !b) continue;
      if (Math.abs(a.cx - b.cx) < 5) {
        // vertical include
        const y1 = a.cy > b.cy ? a.cy - a.ry : a.cy + a.ry;
        const y2 = a.cy > b.cy ? b.cy + b.ry + 2 : b.cy - b.ry - 2;
        out += `<line x1="${a.cx}" y1="${y1}" x2="${b.cx}" y2="${y2}" stroke="#1f2933" stroke-width="1.35" stroke-dasharray="6,4" marker-end="url(#openArrow)"/>`;
        out += `<text x="${a.cx + 10}" y="${(y1 + y2) / 2 + 4}" font-size="12.5" font-style="italic" fill="#334155">«include»</text>`;
      } else {
        // horizontal include
        const x1 = a.cx + a.rx;
        const x2 = b.cx - b.rx - 2;
        out += `<line x1="${x1}" y1="${a.cy}" x2="${x2}" y2="${b.cy}" stroke="#1f2933" stroke-width="1.35" stroke-dasharray="6,4" marker-end="url(#openArrow)"/>`;
        out += `<text x="${(x1 + x2) / 2}" y="${a.cy - 10}" text-anchor="middle" font-size="12.5" font-style="italic" fill="#334155">«include»</text>`;
      }
    }
  }

  // Use case ovals
  for (const [key, p] of Object.entries(pos)) {
    const uc = ucs[key];
    if (!uc) continue;
    const lines = labels[key] || [uc.name];
    out += `<ellipse cx="${p.cx}" cy="${p.cy}" rx="${p.rx}" ry="${p.ry}" fill="#ffffff" stroke="#1f2933" stroke-width="1.5"/>`;
    out += `<text x="${p.cx}" y="${p.cy - 12}" text-anchor="middle" font-size="12" font-weight="600" fill="#2f6fde">${esc(uc.code)}</text>`;
    if (lines.length === 1) {
      out += `<text x="${p.cx}" y="${p.cy + 10}" text-anchor="middle" font-size="13.5" font-weight="700" fill="#1f2933">${esc(lines[0])}</text>`;
    } else {
      out += `<text x="${p.cx}" y="${p.cy + 5}" text-anchor="middle" font-size="13.5" font-weight="700" fill="#1f2933">${esc(lines[0])}</text>`;
      out += `<text x="${p.cx}" y="${p.cy + 21}" text-anchor="middle" font-size="12.5" fill="#1f2933">${esc(lines[1])}</text>`;
    }
  }

  // Explanatory note (SysML v2 comment box with folded corner)
  const nx = 715, ny = 472, nw = 355, nh = 136, fold = 16;
  out += `<polygon points="${nx},${ny} ${nx + nw - fold},${ny} ${nx + nw},${ny + fold} ${nx + nw},${ny + nh} ${nx},${ny + nh}" fill="#fefce8" stroke="#92400e" stroke-width="1.2"/>`;
  out += `<polyline points="${nx + nw - fold},${ny} ${nx + nw - fold},${ny + fold} ${nx + nw},${ny + fold}" fill="none" stroke="#92400e" stroke-width="1.2"/>`;
  const noteLines = [
    "Примечание:",
    "В версии 1.0 единственное действующее лицо —",
    "оператор смены. Расчёт стоимости (UC-03)",
    "выполняется автоматически при оформлении",
    "выезда (UC-02), а контроль мест (UC-04) —",
    "при каждой регистрации въезда (UC-01).",
  ];
  noteLines.forEach((line, i) => {
    out += `<text x="${nx + 14}" y="${ny + 24 + i * 19}" font-size="12.5" ${i === 0 ? 'font-weight="700"' : ""} fill="#1f2933">${esc(line)}</text>`;
  });

  return {
    width: W,
    height: H,
    svg: svgFrame(W, H, "uc ParkUchet_UseCases [варианты использования]", out),
  };
}

// ============================================================ 2. Диаграмма Requirements & Traceability

function buildRequirementsSvg(model) {
  const brs = [];
  const reqs = [];
  const deps = [];
  const sats = [];

  for (const n of walk(model)) {
    if (n.keyword === "requirement" && n.shortId.startsWith("BR-")) {
      brs.push({ id: n.shortId, name: n.name, doc: n.doc });
    } else if (n.keyword === "requirement" && n.shortId.startsWith("REQ-")) {
      reqs.push({ id: n.shortId, name: n.name, doc: n.doc });
    } else if (n.keyword === "dependency") {
      const w = n.words;
      const fromIdx = w.indexOf("from");
      const toIdx = w.indexOf("to");
      if (fromIdx !== -1 && toIdx !== -1) {
        deps.push({
          from: w[fromIdx + 1].split("::").pop(),
          to: w[toIdx + 1].split("::").pop(),
        });
      }
    } else if (n.keyword === "satisfy") {
      const w = n.words;
      const byIdx = w.indexOf("by");
      if (byIdx !== -1) {
        const rawTarget = w[byIdx + 1];
        const shortPart = rawTarget.split("::").pop().replace(/^mainWindow\.workspace\./, "mainWindow.");
        sats.push({ req: w[1], part: shortPart });
      }
    }
  }

  const W = 1520;
  const H = 770;
  const marginX = 36;
  const usableW = W - marginX * 2;

  let out = "";

  // Tier 1: BR-01 .. BR-05
  const brGap = 20;
  const brW = (usableW - brGap * (brs.length - 1)) / brs.length;
  const brY = 66, brH = 122;
  const brBoxes = {};
  brs.forEach((b, i) => {
    const x = marginX + i * (brW + brGap);
    brBoxes[b.name] = { x, y: brY, w: brW, h: brH, cx: x + brW / 2 };
    out += `<rect x="${x}" y="${brY}" width="${brW}" height="${brH}" fill="#f8fbff" stroke="#2f6fde" stroke-width="1.8"/>`;
    out += `<line x1="${x}" y1="${brY + 46}" x2="${x + brW}" y2="${brY + 46}" stroke="#2f6fde" stroke-width="1.2"/>`;
    out += `<text x="${x + brW / 2}" y="${brY + 19}" text-anchor="middle" font-size="12" font-style="italic" fill="#1d4ed8">«requirement» ${esc(b.id)}</text>`;
    out += `<text x="${x + brW / 2}" y="${brY + 38}" text-anchor="middle" font-size="13.5" font-weight="700" fill="#1f2933">${esc(b.name)}</text>`;
    const lines = wrapText(b.doc, brW - 20, 12.5);
    lines.slice(0, 3).forEach((ln, li) => {
      out += `<text x="${x + 10}" y="${brY + 66 + li * 18}" font-size="12.5" fill="#1f2933">${esc(ln)}</text>`;
    });
  });

  // Tier 2: System requirements (8 boxes)
  const reqGap = 14;
  const reqW = (usableW - reqGap * (reqs.length - 1)) / reqs.length;
  const reqY = 300, reqH = 152;
  const reqBoxes = {};
  reqs.forEach((r, i) => {
    const x = marginX + i * (reqW + reqGap);
    reqBoxes[r.name] = { x, y: reqY, w: reqW, h: reqH, cx: x + reqW / 2 };
    out += `<rect x="${x}" y="${reqY}" width="${reqW}" height="${reqH}" fill="#ffffff" stroke="#1f2933" stroke-width="1.5"/>`;
    out += `<line x1="${x}" y1="${reqY + 46}" x2="${x + reqW}" y2="${reqY + 46}" stroke="#1f2933" stroke-width="1.1"/>`;
    out += `<text x="${x + reqW / 2}" y="${reqY + 19}" text-anchor="middle" font-size="11.5" font-style="italic" fill="#334155">«requirement» ${esc(r.id)}</text>`;
    out += `<text x="${x + reqW / 2}" y="${reqY + 38}" text-anchor="middle" font-size="13" font-weight="700" fill="#1f2933">${esc(r.name)}</text>`;
    const lines = wrapText(r.doc, reqW - 16, 12);
    lines.slice(0, 5).forEach((ln, li) => {
      out += `<text x="${x + 8}" y="${reqY + 65 + li * 17}" font-size="12" fill="#1f2933">${esc(ln)}</text>`;
    });
  });

  // Dependency arrows (BR -> REQ)
  for (const d of deps) {
    const a = brBoxes[d.from];
    const b = reqBoxes[d.to];
    if (!a || !b) continue;
    out += `<line x1="${a.cx}" y1="${a.y + a.h}" x2="${b.cx}" y2="${b.y - 3}" stroke="#334155" stroke-width="1.35" stroke-dasharray="6,4" marker-end="url(#openArrowBlue)"/>`;
  }

  // Tier 3: Unique UI parts aligned cleanly under the requirements they satisfy
  const partMap = new Map();
  for (const s of sats) {
    if (!partMap.has(s.part)) partMap.set(s.part, []);
    partMap.get(s.part).push(s.req);
  }
  const partY = 588, partH = 66;
  const partBoxes = {};
  for (const [partName, reqNames] of partMap.entries()) {
    const xs = reqNames.map((rn) => reqBoxes[rn]?.cx ?? 0).filter(Boolean);
    const avgCx = xs.reduce((a, b) => a + b, 0) / xs.length;
    const pw = Math.max(166, Math.min(220, textWidth(partName, 13, true) + 32));
    const px = avgCx - pw / 2;
    partBoxes[partName] = { x: px, y: partY, w: pw, h: partH, cx: avgCx };
    out += `<rect x="${px}" y="${partY}" width="${pw}" height="${partH}" rx="4" fill="#f1f5f9" stroke="#1f2933" stroke-width="1.5"/>`;
    out += `<text x="${avgCx}" y="${partY + 24}" text-anchor="middle" font-size="12" font-style="italic" fill="#475569">«part»</text>`;
    out += `<text x="${avgCx}" y="${partY + 46}" text-anchor="middle" font-size="13" font-weight="700" fill="#1f2933">${esc(partName)}</text>`;
  }

  // Satisfy arrows (UI part -> REQ)
  for (const s of sats) {
    const p = partBoxes[s.part];
    const r = reqBoxes[s.req];
    if (!p || !r) continue;
    const x1 = p.cx;
    const y1 = p.y;
    const x2 = r.cx;
    const y2 = r.y + r.h + 3;
    out += `<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" stroke="#1f2933" stroke-width="1.35" stroke-dasharray="6,4" marker-end="url(#openArrow)"/>`;
    const mx = (x1 + x2) / 2;
    const my = (y1 + y2) / 2;
    const labelOffset = x2 < x1 ? -34 : x2 > x1 ? 34 : 34;
    out += `<text x="${mx + labelOffset}" y="${my + 4}" text-anchor="middle" font-size="12" font-style="italic" fill="#334155">«satisfy»</text>`;
  }

  // Legend
  out += `<text x="${marginX}" y="${H - 54}" font-size="13" font-style="italic" fill="#334155">«dependency»: бизнес-требование → требование к системе</text>`;
  out += `<text x="${marginX}" y="${H - 30}" font-size="13" font-style="italic" fill="#334155">«satisfy»: элементы прототипа GUI (пакет ParkUchet_UI) удовлетворяют требованиям</text>`;

  return {
    width: W,
    height: H,
    svg: svgFrame(W, H, "req ParkUchet_Requirements [бизнес-требования и трассировка]", out),
  };
}

// ============================================================ 3. Макеты GUI из Mockups.sysml (SysML v2 general view)

const UI = {
  WIDTH: 1020,
  GAP: 14,
  PAD: 16,
  INK: "#111111",
  MUTED: "#666666",
  BORDER: "#404040",
  LIGHT_BORDER: "#9ca3af",
  GRID: "#d1d5db",
  BG: "#ffffff",
  HEAD: "#e5e7eb",
  MENU_BG: "#f3f4f6",
  BTN_PRIMARY: "#525252",
  BTN_PRIMARY_BORDER: "#262626",
  BTN_SEC: "#efefef",
  SELECT: "#e5e7eb",
};

const CONTAINERS = new Set(["Window", "Row", "Column", "Card"]);
const FIELDS = new Set(["TextField", "TimeField", "PasswordField", "DateField", "ComboBox"]);

function childWidths(kids, total) {
  const weights = kids.map((k) => parseInt(k.attrs().weight || "1", 10));
  const sum = weights.reduce((a, b) => a + b, 0) || 1;
  const free = total - UI.GAP * Math.max(kids.length - 1, 0);
  return weights.map((w) => (free * w) / sum);
}

function measureHeight(node, w) {
  const t = node.type;
  const a = node.attrs();
  const kids = node.parts();
  if (CONTAINERS.has(t)) {
    const inner = w - (t === "Card" ? 2 * UI.PAD : 0);
    let h = 0;
    if (t === "Row") {
      const ws = childWidths(kids, inner);
      h = Math.max(0, ...kids.map((k, i) => measureHeight(k, ws[i])));
    } else {
      h = kids.reduce((acc, k) => acc + measureHeight(k, inner), 0) + UI.GAP * Math.max(kids.length - 1, 0);
    }
    if (t === "Card") {
      h += 2 * UI.PAD + (a.text ? 16 : 0);
    }
    return h;
  }
  if (t === "MenuBar") return 34;
  if (FIELDS.has(t)) return 34 + (a.label ? 21 : 0);
  if (t === "Button") return 36;
  if (t === "StatCard") return 72;
  if (t === "Table") return 32 * (1 + kids.length);
  return a.text ? 20 : 7;
}

function renderNodeSvg(node, x, y, w) {
  const t = node.type;
  const a = node.attrs();
  const text = a.text || "";
  const h = measureHeight(node, w);
  const kids = node.parts();
  let s = "";

  if (CONTAINERS.has(t)) {
    let cx = x, cy = y, cw = w;
    if (t === "Card") {
      const topOff = text ? 8 : 0;
      s += `<rect x="${x}" y="${y + topOff}" width="${w}" height="${h - topOff}" rx="4" fill="#ffffff" stroke="${UI.LIGHT_BORDER}" stroke-width="1.3"/>`;
      cx += UI.PAD;
      cy += UI.PAD + topOff;
      cw -= 2 * UI.PAD;
      if (text) {
        const titleStr = fitText(text, cw - 12, 14.5, true);
        const tw = textWidth(titleStr, 14.5, true) + 14;
        s += `<rect x="${x + 12}" y="${y - 2}" width="${tw}" height="20" fill="#ffffff"/>`;
        s += `<text x="${x + 19}" y="${y + 13}" font-size="14.5" font-weight="700" fill="${UI.INK}">${esc(titleStr)}</text>`;
        cy += 8;
      }
    }
    if (t === "Row") {
      const ws = childWidths(kids, cw);
      let rx = cx;
      kids.forEach((k, i) => {
        s += renderNodeSvg(k, rx, cy, ws[i]);
        rx += ws[i] + UI.GAP;
      });
    } else {
      let ry = cy;
      for (const k of kids) {
        s += renderNodeSvg(k, cx, ry, cw);
        ry += measureHeight(k, cw) + UI.GAP;
      }
    }
    return s;
  }

  if (t === "MenuBar") {
    const items = Array.isArray(a.items) ? a.items : a.items ? [a.items] : [];
    const active = a.active || "";
    let mx = x + UI.PAD;
    for (const item of items) {
      const label = `${item} ▾`;
      const isAct = item === active;
      const iw = textWidth(label, 13.5, isAct) + 14;
      if (isAct) {
        s += `<rect x="${mx - 6}" y="${y + 4}" width="${iw}" height="26" rx="3" fill="#e5e7eb" stroke="#9ca3af" stroke-width="1"/>`;
      }
      s += `<text x="${mx}" y="${y + 22}" font-size="13.5" font-weight="${isAct ? "700" : "400"}" fill="${UI.INK}">${esc(label)}</text>`;
      mx += iw + 14;
    }
    if (a.user) {
      s += `<text x="${x + w - UI.PAD}" y="${y + 22}" text-anchor="end" font-size="12.5" fill="${UI.MUTED}">${esc(a.user)}</text>`;
    }
    return s;
  }

  if (FIELDS.has(t)) {
    let fy = y;
    if (a.label) {
      s += `<text x="${x}" y="${fy + 15}" font-size="13" fill="${UI.INK}">${esc(fitText(a.label, w, 13, false))}</text>`;
      fy += 21;
    }
    s += `<rect x="${x}" y="${fy}" width="${w}" height="34" fill="#ffffff" stroke="${UI.BORDER}" stroke-width="1.3"/>`;
    const displayText = text || "Введите часть госномера…";
    const textFill = text ? "#333333" : "#888888";
    s += `<text x="${x + 10}" y="${fy + 22}" font-size="14" fill="${textFill}">${esc(fitText(displayText, w - 38, 14))}</text>`;
    if (t === "TimeField") {
      const cx = x + w - 18, cy = fy + 17;
      s += `<circle cx="${cx}" cy="${cy}" r="7.5" fill="none" stroke="${UI.MUTED}" stroke-width="1.3"/>`;
      s += `<polyline points="${cx},${cy - 4} ${cx},${cy} ${cx + 3},${cy + 2}" fill="none" stroke="${UI.MUTED}" stroke-width="1.3"/>`;
    }
    return s;
  }

  if (t === "Button") {
    const primary = a.primary === "true";
    s += `<rect x="${x}" y="${y}" width="${w}" height="36" rx="6" fill="${primary ? UI.BTN_PRIMARY : UI.BTN_SEC}" stroke="${primary ? UI.BTN_PRIMARY_BORDER : UI.BORDER}" stroke-width="1.3"/>`;
    s += `<text x="${x + w / 2}" y="${y + 23}" text-anchor="middle" font-size="14" font-weight="${primary ? "700" : "400"}" fill="${primary ? "#ffffff" : UI.INK}">${esc(fitText(text, w - 16, 14, primary))}</text>`;
    return s;
  }

  if (t === "StatCard") {
    s += `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="4" fill="#fafafa" stroke="${UI.LIGHT_BORDER}" stroke-width="1.2"/>`;
    s += `<rect x="${x}" y="${y}" width="4" height="${h}" rx="2" fill="#404040"/>`;
    s += `<text x="${x + 16}" y="${y + 24}" font-size="12.5" fill="${UI.MUTED}">${esc(fitText(a.label || "", w - 24, 12.5))}</text>`;
    s += `<text x="${x + 16}" y="${y + 56}" font-size="22" font-weight="700" fill="${UI.INK}">${esc(fitText(text, w - 24, 22, true))}</text>`;
    return s;
  }

  if (t === "Table") {
    const cols = Array.isArray(a.columns) ? a.columns : [a.columns];
    const rows = kids.map((r) => ({
      cells: Array.isArray(r.attrs().cells) ? r.attrs().cells : [r.attrs().cells],
      selected: r.attrs().selected === "true",
    }));
    const needs = cols.map((col, j) => {
      const m = Math.max(
        textWidth(col, 13, true),
        ...rows.map((r) => textWidth(r.cells[j] || "", 13, false))
      );
      return m + 24;
    });
    const sumNeed = needs.reduce((p, q) => p + q, 0) || 1;
    const cws = needs.map((n) => (n * w) / sumNeed);
    const totalH = 32 * (rows.length + 1);

    s += `<rect x="${x}" y="${y}" width="${w}" height="32" fill="${UI.HEAD}"/>`;
    const allRows = [{ cells: cols, selected: false, isHead: true }, ...rows];
    allRows.forEach((row, ri) => {
      const ry = y + ri * 32;
      if (row.selected) {
        s += `<rect x="${x + 1}" y="${ry + 1}" width="${w - 2}" height="30" fill="#e5e7eb"/>`;
      }
      let rx = x;
      row.cells.forEach((cell, ci) => {
        const cw = cws[ci] || 60;
        const bold = row.isHead;
        s += `<text x="${rx + 10}" y="${ry + 21}" font-size="13" font-weight="${bold ? "700" : "400"}" fill="${UI.INK}">${esc(fitText(cell, cw - 14, 13, bold))}</text>`;
        rx += cw;
      });
      s += `<line x1="${x}" y1="${ry + 32}" x2="${x + w}" y2="${ry + 32}" stroke="${UI.GRID}" stroke-width="1"/>`;
    });
    s += `<rect x="${x}" y="${y}" width="${w}" height="${totalH}" fill="none" stroke="${UI.BORDER}" stroke-width="1.3"/>`;
    return s;
  }

  // Label
  if (!text) return "";
  const style = a.style || "normal";
  const fontSize = style === "title" ? 16 : style === "muted" || style === "warning" ? 12.5 : 13.5;
  const weight = style === "title" ? "700" : "400";
  const italic = style === "muted" ? ' font-style="italic"' : "";
  const fill = style === "muted" ? UI.MUTED : UI.INK;
  return `<text x="${x}" y="${y + 15}" font-size="${fontSize}" font-weight="${weight}"${italic} fill="${fill}">${esc(fitText(text, w, fontSize, weight === "700"))}</text>`;
}

function buildWindowMockupSvg(winNode) {
  const a = winNode.attrs();
  const kids = winNode.parts();
  const menu = kids[0] && kids[0].type === "MenuBar" ? kids[0] : null;
  const body = menu ? kids.slice(1) : kids;

  const winW = UI.WIDTH;
  const innerW = winW - 2 * UI.PAD;
  const bodyH =
    body.reduce((acc, k) => acc + measureHeight(k, innerW), 0) +
    UI.GAP * Math.max(body.length - 1, 0);

  // SysML v2 rounded «part» block compartments:
  // 1) Header («part» + name : Window) = 54px
  // 2) Attributes (title = "...") = 30px
  // 3) Wireframe UI body (optional MenuBar + padded controls)
  const headH = 54;
  const attrH = 30;
  const menuH = menu ? 34 : 0;
  const contentH = menuH + UI.PAD + bodyH + UI.PAD;
  const partH = headH + attrH + contentH;

  const outerPad = 22;
  const topOffset = 50;
  const W = winW + outerPad * 2;
  const H = topOffset + partH + outerPad;

  const ox = outerPad;
  const oy = topOffset;

  let inner = "";
  // Clip path for rounded SysML v2 part block so MenuBar stays neatly inside corners
  const clipId = `clip_${winNode.name}`;
  inner += `<defs><clipPath id="${clipId}"><rect x="${ox}" y="${oy}" width="${winW}" height="${partH}" rx="14"/></clipPath></defs>`;

  // White background of the SysML v2 «part» block
  inner += `<rect x="${ox}" y="${oy}" width="${winW}" height="${partH}" rx="14" fill="#ffffff"/>`;

  // Clipped inner contents
  inner += `<g clip-path="url(#${clipId})">`;

  // Compartment 1: «part» / name : Window
  inner += `<text x="${ox + winW / 2}" y="${oy + 22}" text-anchor="middle" font-size="13" font-style="italic" fill="#333333">«part»</text>`;
  inner += `<text x="${ox + winW / 2}" y="${oy + 43}" text-anchor="middle" font-size="16" font-weight="700" fill="#111111">${esc(winNode.name)} : Window</text>`;
  inner += `<line x1="${ox}" y1="${oy + headH}" x2="${ox + winW}" y2="${oy + headH}" stroke="#111111" stroke-width="1.3"/>`;

  // Compartment 2: title = "..."
  const attrY = oy + headH;
  inner += `<text x="${ox + 16}" y="${attrY + 20}" font-size="13" fill="#111111">title = "${esc(a.title || "")}"</text>`;
  inner += `<line x1="${ox}" y1="${attrY + attrH}" x2="${ox + winW}" y2="${attrY + attrH}" stroke="#111111" stroke-width="1.3"/>`;

  // Compartment 3: Wireframe UI body
  let curY = attrY + attrH;
  if (menu) {
    inner += `<rect x="${ox}" y="${curY}" width="${winW}" height="${menuH}" fill="${UI.MENU_BG}"/>`;
    inner += renderNodeSvg(menu, ox, curY, winW);
    inner += `<line x1="${ox}" y1="${curY + menuH}" x2="${ox + winW}" y2="${curY + menuH}" stroke="${UI.LIGHT_BORDER}" stroke-width="1.1"/>`;
    curY += menuH;
  }

  curY += UI.PAD;
  for (const k of body) {
    inner += renderNodeSvg(k, ox + UI.PAD, curY, innerW);
    curY += measureHeight(k, innerW) + UI.GAP;
  }

  inner += `</g>`;

  // Crisp outer rounded border of the SysML v2 «part» block on top of clipped contents
  inner += `<rect x="${ox}" y="${oy}" width="${winW}" height="${partH}" rx="14" fill="none" stroke="#111111" stroke-width="2"/>`;

  return {
    width: W,
    height: H,
    svg: svgFrame(W, H, `part [general view] ${winNode.name}`, inner),
  };
}

// ============================================================ SVG -> PNG через Edge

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
  const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), "sysml2png-"));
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

function fileNameForWindow(index, partName) {
  const base = partName
    .replace(/Window$/, "")
    .replace(/(?<!^)([A-Z])/g, "-$1")
    .toLowerCase();
  return `mockup-${String(index).padStart(2, "0")}-${base}.png`;
}

// ============================================================ Точка входа

function main() {
  fs.mkdirSync(IMAGES_DIR, { recursive: true });
  const browser = findBrowser();

  // 1. Use Cases
  const ucModel = parseSysML(fs.readFileSync(path.join(SYSML_DIR, "usecases.sysml"), "utf8"));
  const uc = buildUseCasesSvg(ucModel);
  const ucPng = path.join(IMAGES_DIR, "usecases.png");
  renderSvgToPng(browser, uc.svg, uc.width, uc.height, ucPng, 2);
  console.log("создан", path.relative(path.resolve(SRS_DIR, ".."), ucPng));

  // 2. Requirements & Traceability
  const reqModel = parseSysML(fs.readFileSync(path.join(SYSML_DIR, "requirements.sysml"), "utf8"));
  const req = buildRequirementsSvg(reqModel);
  const reqPng = path.join(IMAGES_DIR, "requirements.png");
  renderSvgToPng(browser, req.svg, req.width, req.height, reqPng, 2);
  console.log("создан", path.relative(path.resolve(SRS_DIR, ".."), reqPng));

  // 3. GUI Mockups
  const uiModel = parseSysML(fs.readFileSync(path.join(SYSML_DIR, "Mockups.sysml"), "utf8"));
  const windows = [...walk(uiModel)].filter((n) => n.keyword === "part" && n.type === "Window");
  if (!windows.length) throw new Error("В Mockups.sysml не найдены части типа Window.");
  windows.forEach((win, idx) => {
    const res = buildWindowMockupSvg(win);
    const target = path.join(IMAGES_DIR, fileNameForWindow(idx + 1, win.name));
    renderSvgToPng(browser, res.svg, res.width, res.height, target, 2);
    console.log("создан", path.relative(path.resolve(SRS_DIR, ".."), target));
  });
}

main();
