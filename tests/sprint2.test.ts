import test from 'node:test';
import assert from 'node:assert/strict';
import { loginVisitor, isSessionValid, SESSION_TTL_MS } from '../src/domain/auth';
import { buildQrMatrix, renderQrSvg } from '../src/domain/qr';
import { exportTicketPdfBytes } from '../src/domain/pdfExport';
import { MockApi, ApiError } from '../src/api/mockApi';
import { EventApi } from '../src/api/eventApi';
import { EVENTS } from '../src/data/events';

test('FEAT-07: авторизация создаёт сессию с JWT и проверяет срок действия', () => {
  const now = Date.parse('2026-11-20T10:00:00Z');
  const session = loginVisitor('Visitor@Example.com', 'secret123', now);
  assert.equal(session.email, 'visitor@example.com');
  assert.ok(session.token.startsWith('jwt.mock.'));
  assert.equal(isSessionValid(session, now + 1000), true);
  assert.equal(isSessionValid(session, now + SESSION_TTL_MS + 1), false);
  assert.throws(() => loginVisitor('invalid-email', '1234'));
  assert.throws(() => loginVisitor('a@b.by', '12'));
});

test('FEAT-01: генерация детерминированной матрицы QR и валидного SVG (ADR-001)', () => {
  const m1 = buildQrMatrix('EVENTPASS|ord-1|tkt-1|ev-1');
  const m2 = buildQrMatrix('EVENTPASS|ord-1|tkt-1|ev-1');
  assert.equal(m1.length, 21);
  assert.deepEqual(m1, m2);

  const svg = renderQrSvg('EVENTPASS|ord-1|tkt-1|ev-1', 168);
  assert.ok(svg.startsWith('<svg '));
  assert.ok(svg.endsWith('</svg>'));
  assert.ok(svg.includes('role="img"'));
});

test('FEAT-03 & FEAT-06: оформление заказа по активной брони, выпуск билетов и история', () => {
  let clock = Date.parse('2026-11-20T12:00:00Z');
  const cloned = structuredClone(EVENTS);
  const api: EventApi = new MockApi(cloned, () => clock);

  const ev = api.listEvents()[0];
  const tt = ev.ticketTypes[0];
  const initialFree = tt.free;

  api.reserve('sess-1', [{ eventId: ev.id, ticketTypeId: tt.id, quantity: 2 }]);
  const order = api.checkout({
    sessionId: 'sess-1',
    userId: 'usr-visitor',
    email: 'visitor@example.com',
    promoCode: 'WELCOME10',
  });

  assert.equal(order.tickets.length, 2);
  assert.equal(order.tickets[0].status, 'Valid');
  assert.ok(order.tickets[0].qrPayload.includes(order.id));
  assert.equal(order.emailSentTo, 'visitor@example.com');
  assert.equal(api.listOrders('usr-visitor').length, 1);

  const afterEv = api.listEvents().find((e) => e.id === ev.id)!;
  assert.equal(afterEv.ticketTypes[0].free, initialFree - 2);
});

test('FEAT-03: попытка оформить заказ после истечения брони возвращает 410', () => {
  let clock = Date.parse('2026-11-20T12:00:00Z');
  const api: EventApi = new MockApi(structuredClone(EVENTS), () => clock);
  const ev = api.listEvents()[0];
  const tt = ev.ticketTypes[0];

  api.reserve('sess-exp', [{ eventId: ev.id, ticketTypeId: tt.id, quantity: 1 }]);
  clock += 16 * 60 * 1000;

  assert.throws(
    () =>
      api.checkout({
        sessionId: 'sess-exp',
        userId: 'usr-visitor',
        email: 'visitor@example.com',
      }),
    (err: unknown) => err instanceof ApiError && err.status === 410,
  );
});

test('FEAT-08: клиентский экспорт билета в формат PDF 1.4', () => {
  const bytes = exportTicketPdfBytes({
    id: 'tkt-42',
    orderId: 'ord-7',
    eventId: 'ev-1',
    eventTitle: 'Jazz Night',
    eventDate: '2026-12-01',
    venue: 'Minsk Arena',
    ticketTypeId: 'tt-1',
    ticketName: 'VIP',
    unitPriceMinor: 5000,
    qrPayload: 'EVENTPASS|ord-7|tkt-42|ev-1',
    status: 'Valid',
  });
  const text = new TextDecoder().decode(bytes);
  assert.ok(text.startsWith('%PDF-1.4'));
  assert.ok(text.includes('Ticket ID: tkt-42'));
  assert.ok(text.endsWith('%%EOF'));
});
