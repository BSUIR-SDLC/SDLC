#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
sysml2png.py – построение PNG-изображений из моделей SysML v2 (текстовая нотация).

Из моделей srs/models получаются:
  * мокапы экранов (Mockups.sysml + UiKit.sysml) – рисуются средствами Pillow по дереву частей;
  * контекстная диаграмма и карта экранов (Context.sysml) – строятся средствами Graphviz.

Скрипт разбирает только подмножество SysML v2, достаточное для этих моделей:
пакеты, определения (part def, enum def, state def, item def), использования частей,
атрибуты (в том числе переопределения ':>>'), списки значений, doc-комментарии,
соединения (connection ... connect ... to ...) и переходы автомата (transition ... first ... accept ... then ...).

Использование:
    python srs/tools/sysml2png.py [--models srs/models] [--out srs/images]

Требуется: Python 3.9+, пакет Pillow, программа dot из пакета Graphviz.
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont

# ----------------------------------------------------------------------------
# 1. Лексический и синтаксический разбор
# ----------------------------------------------------------------------------

TOKEN_RE = re.compile(
    r'''
    (?P<string>"(?:[^"\\]|\\.)*")
  | (?P<number>-?\d+(?:\.\d+)?)
  | (?P<sym>:>>|:>|::|\.\.|[{}();:=,\[\]])
  | (?P<ident>[^\W\d]\w*)
    ''',
    re.VERBOSE | re.UNICODE,
)


def preprocess(text):
    """Преобразует doc-комментарии в строки и удаляет остальные комментарии."""
    text = re.sub(r'doc\s*/\*+(.*?)\*+/',
                  lambda m: 'doc "%s" ;' % " ".join(m.group(1).split()).replace('"', "'"),
                  text, flags=re.S)
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'//[^\n]*', ' ', text)
    return text


def tokenize(text):
    tokens = []
    for m in TOKEN_RE.finditer(text):
        kind = m.lastgroup
        value = m.group(kind)
        if kind == 'string':
            value = bytes(value[1:-1], 'utf-8').decode('unicode_escape') if '\\' in value else value[1:-1]
        tokens.append((kind, value))
    return tokens


class Node:
    """Узел модели: использование части, состояние и т. п."""

    def __init__(self, kind, name, type_name=None):
        self.kind = kind            # 'part', 'state', 'connection', ...
        self.name = name
        self.type = type_name
        self.attrs = {}
        self.children = []
        self.doc = None
        self.extra = {}


class Model:
    def __init__(self):
        self.types = {}             # имя типа -> {'super': имя, 'defaults': {...}}
        self.parts = []             # использования частей верхнего уровня (экраны, контекст)
        self.states = {}            # имя автомата -> Node
        self.transitions = {}       # имя автомата -> список (откуда, событие, куда)


class Parser:
    def __init__(self, tokens, model):
        self.t = tokens
        self.i = 0
        self.m = model

    # --- вспомогательные методы ---
    def peek(self, k=0):
        j = self.i + k
        return self.t[j] if j < len(self.t) else (None, None)

    def next(self):
        tok = self.peek()
        self.i += 1
        return tok

    def accept(self, value):
        if self.peek()[1] == value:
            self.i += 1
            return True
        return False

    def skip_statement(self):
        """Пропускает оператор до ';' либо блок {...}."""
        depth = 0
        while self.i < len(self.t):
            kind, v = self.next()
            if kind == 'sym' and v == '{':
                depth += 1
            elif kind == 'sym' and v == '}':
                depth -= 1
                if depth <= 0:
                    return
            elif kind == 'sym' and v == ';' and depth == 0:
                return

    # --- значения ---
    def parse_value(self):
        kind, v = self.peek()
        if kind == 'sym' and v == '(':
            self.next()
            items = []
            while not self.accept(')'):
                items.append(self.parse_value())
                self.accept(',')
            return items
        self.next()
        if kind == 'number':
            return float(v) if '.' in v else int(v)
        if kind == 'string':
            return v
        # идентификаторы, true/false, перечисления Type::value
        name = v
        while self.peek()[1] == '::':
            self.next()
            name += '::' + self.next()[1]
        if name == 'true':
            return True
        if name == 'false':
            return False
        return name

    # --- операторы ---
    def parse_block(self, owner=None, in_def=None):
        """Разбирает содержимое {...}; owner – узел-использование, in_def – имя определения типа."""
        while True:
            kind, v = self.peek()
            if kind is None or (kind == 'sym' and v == '}'):
                return
            self.parse_statement(owner, in_def)

    def parse_statement(self, owner, in_def):
        kind, v = self.peek()
        if v in ('private', 'abstract'):
            self.next()
            return self.parse_statement(owner, in_def)
        if v == 'package':
            self.next()
            self.next()
            self.expect('{')
            self.parse_block(owner, in_def)
            self.expect('}')
            return
        if v == 'import':
            return self.skip_statement()
        if v == 'enum':
            return self.skip_statement()
        if v == 'doc':
            self.next()
            _, text = self.next()
            self.accept(';')
            if owner is not None:
                owner.doc = text
            return
        if v == 'attribute':
            return self.parse_attribute(owner, in_def)
        if v == 'part':
            return self.parse_part(owner)
        if v == 'item':
            return self.skip_statement()
        if v == 'state':
            return self.parse_state(owner)
        if v == 'connection':
            return self.parse_connection(owner)
        if v in ('entry', 'transition'):
            return self.parse_state_member(owner)
        return self.skip_statement()

    def expect(self, value):
        kind, v = self.next()
        if v != value:
            raise SyntaxError("ожидалось %r, получено %r (позиция %d)" % (value, v, self.i))

    def parse_attribute(self, owner, in_def):
        self.next()  # attribute
        self.accept(':>>')
        name = self.next()[1]
        if self.accept(':'):
            self.next()                      # имя типа
            if self.accept('['):
                while not self.accept(']'):
                    self.next()
        value = None
        has_value = False
        if self.accept('='):
            value = self.parse_value()
            has_value = True
        self.accept(';')
        if has_value:
            if owner is not None:
                owner.attrs[name] = value
            elif in_def:
                self.m.types[in_def]['defaults'][name] = value

    def parse_part(self, owner):
        self.next()  # part
        if self.peek()[1] == 'def':
            self.next()
            name = self.next()[1]
            sup = None
            if self.accept(':>'):
                sup = self.next()[1]
            self.m.types[name] = {'super': sup, 'defaults': {}}
            if self.accept('{'):
                self.parse_block(None, name)
                self.expect('}')
            else:
                self.accept(';')
            return
        name = self.next()[1]
        type_name = None
        if self.accept(':'):
            type_name = self.next()[1]
            if self.accept('['):
                while not self.accept(']'):
                    self.next()
        node = Node('part', name, type_name)
        if self.accept('{'):
            self.parse_block(node, None)
            self.expect('}')
        else:
            self.accept(';')
        if owner is None:
            self.m.parts.append(node)
        else:
            owner.children.append(node)

    def parse_connection(self, owner):
        self.next()  # connection
        name = self.next()[1]
        self.expect('connect')
        a = self.next()[1]
        self.expect('to')
        b = self.next()[1]
        node = Node('connection', name)
        node.extra = {'from': a, 'to': b}
        if self.accept('{'):
            self.parse_block(node, None)
            self.expect('}')
        else:
            self.accept(';')
        if owner is not None:
            owner.children.append(node)

    def parse_state(self, owner):
        self.next()  # state
        if self.peek()[1] == 'def':
            self.next()
            name = self.next()[1]
            node = Node('statedef', name)
            self.expect('{')
            self.parse_block(node, None)
            self.expect('}')
            self.m.states[name] = node
            return
        name = self.next()[1]
        node = Node('state', name)
        if self.accept('{'):
            self.parse_block(node, None)
            self.expect('}')
        else:
            self.accept(';')
        if owner is not None:
            owner.children.append(node)

    def parse_state_member(self, owner):
        kind = self.next()[1]
        if kind == 'entry':
            self.accept(';')
            if self.accept('then'):
                target = self.next()[1]
                self.accept(';')
                owner.extra['initial'] = target
            return
        # transition NAME first A accept EVENT then B ;
        name = self.next()[1]
        self.expect('first')
        a = self.next()[1]
        self.expect('accept')
        ev = self.next()[1]
        self.expect('then')
        b = self.next()[1]
        self.accept(';')
        owner.extra.setdefault('transitions', []).append((name, a, ev, b))


def parse_file(path, model):
    with open(path, encoding='utf-8') as f:
        text = preprocess(f.read())
    parser = Parser(tokenize(text), model)
    while parser.peek()[0] is not None:
        parser.parse_statement(None, None)


# ----------------------------------------------------------------------------
# 2. Вычисление эффективных атрибутов и вида элементов
# ----------------------------------------------------------------------------

KINDS = ['Window', 'Row', 'Column', 'Panel', 'SideBar', 'Label', 'Link', 'TextField',
         'PasswordField', 'DateField', 'Select', 'Checkbox', 'Button', 'StatCard',
         'ProgressBar', 'TableRow', 'Table', 'Chart']


def type_chain(model, type_name):
    chain = []
    while type_name and type_name in model.types:
        chain.append(type_name)
        type_name = model.types[type_name]['super']
    return chain


def widget_kind(model, node):
    for t in type_chain(model, node.type):
        if t in KINDS:
            return t
    return 'Column'


def effective_attrs(model, node):
    attrs = {}
    for t in reversed(type_chain(model, node.type)):
        attrs.update(model.types[t]['defaults'])
    attrs.update(node.attrs)
    return attrs


# ----------------------------------------------------------------------------
# 3. Отрисовка мокапов (Pillow)
# ----------------------------------------------------------------------------

S = 1.6          # масштаб изображения
GAP = 10
PAD = 14

C = {
    'bg': '#f3f4f6', 'panel': '#ffffff', 'border': '#d1d5db', 'text': '#111827',
    'muted': '#6b7280', 'primary': '#0f766e', 'sidebar': '#1f2937', 'danger': '#dc2626',
    'good': '#16a34a', 'warn': '#d97706', 'field': '#9ca3af', 'head': '#eef0f3',
    'link': '#2563eb', 'title': '#e5e7eb',
}
PALETTE = ['#0f766e', '#2563eb', '#f59e0b', '#8b5cf6', '#ef4444', '#10b981', '#6b7280', '#ec4899']


def find_font(bold=False):
    names = ['DejaVuSans-Bold.ttf'] if bold else ['DejaVuSans.ttf']
    dirs = ['/usr/share/fonts/truetype/dejavu', 'C:/Windows/Fonts', '/Library/Fonts',
            '/usr/share/fonts/TTF', os.path.expanduser('~/.fonts')]
    alt = ['arialbd.ttf'] if bold else ['arial.ttf']
    for d in dirs:
        for n in names + alt:
            p = os.path.join(d, n)
            if os.path.exists(p):
                return p
    return None


_FONT_CACHE = {}


def font(size, bold=False):
    key = (size, bold)
    if key not in _FONT_CACHE:
        path = find_font(bold)
        _FONT_CACHE[key] = ImageFont.truetype(path, int(round(size * S))) if path else ImageFont.load_default()
    return _FONT_CACHE[key]


def tw(text, size, bold=False):
    return font(size, bold).getlength(text) / S


def wrap(text, size, width, bold=False):
    words = text.split()
    lines, cur = [], ''
    for w in words:
        trial = (cur + ' ' + w).strip()
        if tw(trial, size, bold) <= width or not cur:
            cur = trial
        else:
            lines.append(cur)
            cur = w
    if cur:
        lines.append(cur)
    return lines or ['']


class Canvas:
    def __init__(self, model, width, height):
        self.model = model
        self.im = Image.new('RGB', (int(width * S), int(height * S)), C['bg'])
        self.d = ImageDraw.Draw(self.im)

    # примитивы (координаты в базовых единицах)
    def rect(self, x, y, w, h, fill=None, outline=None, r=0, width=1):
        box = [x * S, y * S, (x + w) * S - 1, (y + h) * S - 1]
        if r:
            self.d.rounded_rectangle(box, radius=r * S, fill=fill, outline=outline, width=width)
        else:
            self.d.rectangle(box, fill=fill, outline=outline, width=width)

    def text(self, x, y, s, size=12.5, fill=None, bold=False, anchor='la'):
        self.d.text((x * S, y * S), s, font=font(size, bold), fill=fill or C['text'], anchor=anchor)

    def line(self, pts, fill, width=1):
        self.d.line([(px * S, py * S) for px, py in pts], fill=fill, width=max(1, int(width * S)))


# --- измерение высоты ---

def measure(cv, node, w):
    m = cv.model
    kind = widget_kind(m, node)
    a = effective_attrs(m, node)
    if kind == 'Label':
        style = a.get('style', 'normal').split('::')[-1]
        size, bold = {'heading': (16, True), 'normal': (13, False)}.get(style, (12, False))
        n = len(wrap(a.get('text', ''), size, w, bold))
        return n * (size + 7)
    if kind == 'Link':
        return 20
    if kind in ('TextField', 'PasswordField', 'DateField', 'Select'):
        return (20 if a.get('label') else 0) + 32
    if kind == 'Checkbox':
        return 26
    if kind == 'Button':
        return 34
    if kind == 'StatCard':
        return 72
    if kind == 'ProgressBar':
        return 38
    if kind == 'Table':
        rows = [c for c in node.children if widget_kind(m, c) == 'TableRow']
        return 30 + 28 * len(rows)
    if kind == 'Chart':
        return a.get('height', 190)
    if kind == 'Panel':
        h = 2 * PAD + (26 if a.get('text') else 0)
        kids = node.children
        for i, ch in enumerate(kids):
            h += measure(cv, ch, w - 2 * PAD) + (GAP if i else 0)
        return h
    if kind == 'Row':
        return row_layout(cv, node, w)[1]
    if kind == 'Column':
        kids = [c for c in node.children if c.kind == 'part']
        return sum(measure(cv, c, w) for c in kids) + GAP * max(0, len(kids) - 1)
    return 20


def row_layout(cv, node, w):
    m = cv.model
    kids = [c for c in node.children if c.kind == 'part']
    weights = [max(1, int(effective_attrs(m, c).get('weight', 1))) for c in kids]
    total = sum(weights)
    avail = w - GAP * (len(kids) - 1)
    widths = [avail * wt / total for wt in weights]
    h = max([measure(cv, c, wd) for c, wd in zip(kids, widths)] + [0])
    return widths, h


# --- рисование ---

def draw_node(cv, node, x, y, w, h=None):
    m = cv.model
    kind = widget_kind(m, node)
    a = effective_attrs(m, node)
    mh = measure(cv, node, w)
    h = max(h or 0, mh)

    if kind == 'Label':
        style = a.get('style', 'normal').split('::')[-1]
        size, bold = {'heading': (16, True), 'normal': (13, False)}.get(style, (12, False))
        color = {'muted': C['muted'], 'danger': C['danger']}.get(style, C['text'])
        for i, line in enumerate(wrap(a.get('text', ''), size, w, bold)):
            cv.text(x, y + i * (size + 7), line, size, color, bold)
    elif kind == 'Link':
        t = a.get('text', '')
        cv.text(x, y + 1, t, 13, C['link'])
        cv.line([(x, y + 19), (x + tw(t, 13), y + 19)], C['link'])
    elif kind in ('TextField', 'PasswordField', 'DateField', 'Select'):
        yy = y
        if a.get('label'):
            cv.text(x, yy, a['label'], 11.5, '#374151', True)
            yy += 20
        cv.rect(x, yy, w, 32, fill='#ffffff', outline=C['field'], r=4)
        txt = a.get('text', '')
        color = C['muted'] if txt in ('Поиск',) else C['text']
        cv.text(x + 10, yy + 8, txt, 13, color)
        if kind == 'Select':
            cx, cy = x + w - 16, yy + 16
            cv.d.polygon([((cx - 4) * S, (cy - 2) * S), ((cx + 4) * S, (cy - 2) * S), (cx * S, (cy + 3) * S)], fill='#4b5563')
        if kind == 'DateField':
            cx, cy = x + w - 22, yy + 9
            cv.rect(cx, cy, 14, 14, outline='#4b5563', r=2)
            cv.line([(cx, cy + 4), (cx + 14, cy + 4)], '#4b5563')
    elif kind == 'Checkbox':
        checked = bool(a.get('checked', False))
        cv.rect(x, y + 3, 16, 16, fill=C['primary'] if checked else '#ffffff',
                outline=C['primary'] if checked else C['field'], r=3)
        if checked:
            cv.line([(x + 3.5, y + 11.5), (x + 7, y + 15), (x + 13, y + 7)], '#ffffff', 2)
        cv.text(x + 24, y + 3, a.get('text', ''), 13)
    elif kind == 'Button':
        primary = bool(a.get('primary', False))
        cv.rect(x, y, w, 34, fill=C['primary'] if primary else '#ffffff',
                outline=C['primary'] if primary else C['field'], r=5)
        t = a.get('text', '')
        cv.text(x + w / 2, y + 17, t, 12.5, '#ffffff' if primary else C['text'], True, anchor='mm')
    elif kind == 'StatCard':
        cv.rect(x, y, w, h, fill=C['panel'], outline=C['border'], r=8)
        cv.text(x + 12, y + 10, a.get('label', ''), 11.5, C['muted'])
        tone = str(a.get('tone', 'neutral')).split('::')[-1]
        color = {'positive': C['good'], 'negative': C['danger']}.get(tone, C['text'])
        cv.text(x + 12, y + 33, a.get('text', ''), 20, color, True)
    elif kind == 'ProgressBar':
        v = int(a.get('value', 0))
        label = a.get('text', '')
        cv.text(x, y, label, 12, C['text'])
        if '%' not in label:
            cv.text(x + w, y, '%d %%' % v, 12, C['muted'], True, anchor='ra')
        color = C['danger'] if v >= 100 else (C['warn'] if v >= 80 else C['good'])
        cv.rect(x, y + 20, w, 10, fill='#e5e7eb', r=5)
        fw = max(8, w * min(v, 100) / 100)
        cv.rect(x, y + 20, fw, 10, fill=color, r=5)
    elif kind == 'Table':
        draw_table(cv, node, x, y, w)
    elif kind == 'Chart':
        draw_chart(cv, node, a, x, y, w, h)
    elif kind == 'Panel':
        cv.rect(x, y, w, h, fill=C['panel'], outline=C['border'], r=8)
        yy = y + PAD
        if a.get('text'):
            cv.text(x + PAD, yy, a['text'], 14.5, C['text'], True)
            yy += 26
        for i, ch in enumerate(node.children):
            ch_h = measure(cv, ch, w - 2 * PAD)
            draw_node(cv, ch, x + PAD, yy, w - 2 * PAD)
            yy += ch_h + GAP
    elif kind == 'Row':
        widths, rh = row_layout(cv, node, w)
        xx = x
        kids = [c for c in node.children if c.kind == 'part']
        for ch, cw in zip(kids, widths):
            ck = widget_kind(m, ch)
            draw_node(cv, ch, xx, y, cw, h if ck in ('Panel', 'StatCard') else None)
            xx += cw + GAP
    elif kind == 'Column':
        yy = y
        for ch in [c for c in node.children if c.kind == 'part']:
            ch_h = measure(cv, ch, w)
            draw_node(cv, ch, x, yy, w)
            yy += ch_h + GAP
    return h


def cell_color(text):
    if text.startswith('−') or text in ('превышен',):
        return C['danger']
    if text.startswith('+') and len(text) > 1 and text[1].isdigit():
        return C['good']
    if text == 'хватит':
        return C['good']
    if re.match(r'^до \d\d\.\d\d$', text):
        return C['warn']
    if '·' in text and ('Изменить' in text):
        return C['link']
    return C['text']


def draw_table(cv, node, x, y, w):
    m = cv.model
    a = effective_attrs(m, node)
    cols = a.get('columns', [])
    rows = [effective_attrs(m, c).get('cells', []) for c in node.children if widget_kind(m, c) == 'TableRow']
    # ширины столбцов пропорционально содержимому
    need = []
    for i, name in enumerate(cols):
        mx = max([tw(name, 12, True)] + [tw(str(r[i]), 12) for r in rows if i < len(r)]) + 20
        need.append(mx)
    scale = w / sum(need)
    widths = [n * scale for n in need]
    numeric = []
    for i in range(len(cols)):
        vals = [str(r[i]) for r in rows if i < len(r)]
        numeric.append(bool(vals) and all(re.match(r'^[−+]?[\d\s,]+( BYN| %)?$', v) for v in vals))
    cv.rect(x, y, w, 30, fill=C['head'], outline=C['border'])
    xx = x
    for i, name in enumerate(cols):
        if numeric[i]:
            cv.text(xx + widths[i] - 8, y + 8, name, 12, C['text'], True, anchor='ra')
        else:
            cv.text(xx + 8, y + 8, name, 12, C['text'], True)
        xx += widths[i]
    yy = y + 30
    for r in rows:
        cv.rect(x, yy, w, 28, fill='#ffffff', outline=C['border'])
        xx = x
        for i, cell in enumerate(r):
            cell = str(cell)
            maxw = widths[i] - 12
            while tw(cell, 12) > maxw and len(cell) > 3:
                cell = cell[:-2] + '…'
            color = cell_color(cell)
            if numeric[i]:
                cv.text(xx + widths[i] - 8, yy + 7, cell, 12, color, False, anchor='ra')
            else:
                cv.text(xx + 8, yy + 7, cell, 12, color)
            xx += widths[i]
        yy += 28


def draw_chart(cv, node, a, x, y, w, h):
    kind = str(a.get('kind', 'bar')).split('::')[-1]
    vals = [float(v) for v in a.get('values', [])]
    labels = [str(s) for s in a.get('labels', [])]
    ch = a.get('height', 190)
    cv.rect(x, y, w, ch, fill='#f9fafb', outline='#e5e7eb', r=4)
    if kind == 'pie':
        total = sum(vals)
        size = ch - 24
        cx0, cy0 = x + 14, y + 12
        start = -90.0
        for i, v in enumerate(vals):
            end = start + 360.0 * v / total
            cv.d.pieslice([cx0 * S, cy0 * S, (cx0 + size) * S, (cy0 + size) * S], start, end,
                          fill=PALETTE[i % len(PALETTE)], outline='#ffffff', width=2)
            start = end
        lx = cx0 + size + 24
        ly = y + 14
        step = min(22, (ch - 24) / max(1, len(vals)))
        for i, v in enumerate(vals):
            cv.rect(lx, ly + i * step + 2, 12, 12, fill=PALETTE[i % len(PALETTE)], r=2)
            cv.text(lx + 20, ly + i * step, '%s – %d %%' % (labels[i], round(100 * v / total)), 12)
    else:
        left, bottom, top = x + 44, y + ch - 26, y + 22
        right = x + w - 14
        vmax = max(vals) * 1.15
        cv.line([(left, top), (left, bottom), (right, bottom)], '#6b7280', 1)
        for k in range(1, 4):
            gy = bottom - (bottom - top) * k / 3
            cv.line([(left, gy), (right, gy)], '#e5e7eb', 1)
            cv.text(left - 6, gy - 7, '%d' % round(vmax * k / 3), 10, C['muted'], anchor='ra')
        n = len(vals)
        step = (right - left) / n
        pts = []
        for i, v in enumerate(vals):
            cx = left + step * (i + 0.5)
            hy = bottom - (bottom - top) * v / vmax
            if kind == 'bar':
                bw = step * 0.55
                cv.rect(cx - bw / 2, hy, bw, bottom - hy, fill=C['primary'], r=2)
                cv.text(cx, hy - 14, '%d' % round(v), 10, C['text'], anchor='ma')
            else:
                pts.append((cx, hy))
            cv.text(cx, bottom + 5, labels[i], 10.5, C['muted'], anchor='ma')
        if kind == 'line':
            cv.line(pts, C['primary'], 2.2)
            for px, py in pts:
                cv.rect(px - 3.5, py - 3.5, 7, 7, fill='#ffffff', outline=C['primary'], r=4, width=2)


def render_window(model, node):
    a = effective_attrs(model, node)
    width = int(a.get('width', 1100))
    side = None
    content = []
    for ch in node.children:
        if ch.kind != 'part':
            continue
        if widget_kind(model, ch) == 'SideBar':
            side = ch
        else:
            content.append(ch)
    side_w = 210 if side else 0
    body_w = width - side_w - 2 * PAD
    probe = Canvas(model, width, 10)
    content_h = sum(measure(probe, c, body_w) for c in content) + GAP * max(0, len(content) - 1)
    body_h = max(content_h + 2 * PAD, 300 if side else 0)
    if side:
        body_h = max(body_h, 70 + 38 * len(effective_attrs(model, side).get('items', [])) + 20)
    title_h, status_h = 34, 26
    total = title_h + body_h + status_h
    cv = Canvas(model, width, total)
    cv.rect(0, 0, width, total, fill=C['bg'], outline='#9ca3af')
    # заголовок окна
    cv.rect(0, 0, width, title_h, fill=C['title'])
    cv.rect(12, 10, 14, 14, fill=C['primary'], r=3)
    cv.text(34, 8, a.get('title', ''), 13, C['text'], True)
    for i, sym in enumerate(['–', '□', '×']):
        cv.text(width - 78 + i * 26, 6, sym, 15, '#374151', anchor='ma')
    # боковое меню
    if side:
        sa = effective_attrs(model, side)
        cv.rect(0, title_h, side_w, body_h, fill=C['sidebar'])
        cv.text(18, title_h + 18, 'BudgetTrack', 17, '#ffffff', True)
        yy = title_h + 60
        for item in sa.get('items', []):
            if item == sa.get('active'):
                cv.rect(8, yy, side_w - 16, 34, fill=C['primary'], r=5)
                cv.text(22, yy + 8, item, 13, '#ffffff', True)
            else:
                cv.text(22, yy + 8, item, 13, '#d1d5db')
            yy += 38
    # содержимое
    y = title_h + PAD
    x = side_w + PAD
    for c in content:
        h = measure(cv, c, body_w)
        draw_node(cv, c, x, y, body_w)
        y += h + GAP
    # строка состояния
    sy = total - status_h
    cv.rect(0, sy, width, status_h, fill=C['title'])
    cv.text(12, sy + 6, a.get('status', ''), 11, C['muted'])
    return cv.im


# ----------------------------------------------------------------------------
# 4. Контекстная диаграмма и карта экранов (Graphviz)
# ----------------------------------------------------------------------------

def dot_escape(s):
    return s.replace('"', "'")


def run_dot(source, out_path, dpi=150):
    with tempfile.NamedTemporaryFile('w', suffix='.dot', delete=False, encoding='utf-8') as f:
        f.write(source)
        path = f.name
    try:
        subprocess.run(['dot', '-Tpng', '-Gdpi=%d' % dpi, path, '-o', out_path], check=True)
    finally:
        os.unlink(path)


FONT_NAME = 'DejaVu Sans'


def build_context(model, out_path):
    ctx = [p for p in model.parts if p.name == 'systemContext'][0]
    parts = {c.name: c for c in ctx.children if c.kind == 'part'}
    lines = ['digraph G {', 'rankdir=TB; nodesep=0.6; ranksep=1.0; bgcolor="white";',
             'node [fontname="%s", fontsize=12, margin="0.2,0.12"];' % FONT_NAME,
             'edge [fontname="%s", fontsize=10, color="#4b5563"];' % FONT_NAME]
    for name, p in parts.items():
        t = p.type or ''
        label = '%s\\n«%s»' % (dot_escape(p.doc or name), t)
        if t == 'Person':
            attrs = 'shape=ellipse, style=filled, fillcolor="#f3f4f6"'
        elif t == 'DesktopApplication':
            attrs = 'shape=box, style="rounded,filled", fillcolor="#ccfbf1", penwidth=2'
        elif t == 'LocalDatabase':
            attrs = 'shape=cylinder, style=filled, fillcolor="#fef3c7"'
        elif t == 'FileStorage':
            attrs = 'shape=folder, style=filled, fillcolor="#e0e7ff"'
        else:
            attrs = 'shape=box, style="rounded,dashed"'
        lines.append('%s [label="%s", %s];' % (name, label, attrs))
    for c in ctx.children:
        if c.kind == 'connection':
            lines.append('%s -> %s [label="%s", dir=both, arrowtail=none];' %
                         (c.extra['from'], c.extra['to'], dot_escape(c.doc or '')))
    lines.append('}')
    run_dot('\n'.join(lines), out_path)


def build_flow(model, out_path):
    sd = list(model.states.values())[0]
    states = {c.name: c for c in sd.children if c.kind == 'state'}
    lines = ['digraph G {', 'rankdir=TB; nodesep=0.5; ranksep=0.7; bgcolor="white";',
             'node [fontname="%s", fontsize=13, shape=box, style="rounded,filled", fillcolor="#f3f4f6", margin="0.12,0.06"];' % FONT_NAME,
             'edge [fontname="%s", fontsize=11, color="#4b5563"];' % FONT_NAME,
             'start [shape=circle, label="", width=0.2, fillcolor="#1f2937", style=filled];']
    for name, s in states.items():
        lines.append('%s [label="%s\\n%s"];' % (name, dot_escape(s.doc or name), name))
    lines.append('start -> %s;' % sd.extra.get('initial', list(states)[0]))
    for (_, a, ev, b) in sd.extra.get('transitions', []):
        lines.append('%s -> %s [label="%s"];' % (a, b, ev))
    lines.append('}')
    run_dot('\n'.join(lines), out_path)


# ----------------------------------------------------------------------------
# 5. Основная программа
# ----------------------------------------------------------------------------

def kebab(name):
    return re.sub(r'(?<!^)(?=[A-Z])', '-', name).lower()


def main():
    ap = argparse.ArgumentParser(description='Построение PNG из моделей SysML v2')
    ap.add_argument('--models', default=os.path.join('srs', 'models'))
    ap.add_argument('--out', default=os.path.join('srs', 'images'))
    args = ap.parse_args()

    model = Model()
    for fn in ('UiKit.sysml', 'Mockups.sysml', 'Context.sysml'):
        parse_file(os.path.join(args.models, fn), model)
    os.makedirs(args.out, exist_ok=True)

    n = 0
    for node in model.parts:
        if node.type == 'Window':
            n += 1
            base = kebab(node.name[:-6] if node.name.endswith('Screen') else node.name)
            path = os.path.join(args.out, 'mockup-%02d-%s.png' % (n, base))
            render_window(model, node).save(path)
            print('мокап:', path)
    ctx_path = os.path.join(args.out, 'context.png')
    build_context(model, ctx_path)
    print('контекст:', ctx_path)
    flow_path = os.path.join(args.out, 'screen-flow.png')
    build_flow(model, flow_path)
    print('карта экранов:', flow_path)


if __name__ == '__main__':
    try:
        main()
    except (OSError, subprocess.CalledProcessError, SyntaxError) as e:
        print('Ошибка:', e, file=sys.stderr)
        sys.exit(1)
