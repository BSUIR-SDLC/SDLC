import { EventItem, IssuedTicket, OrderRecord } from '../domain/types';
import { RESERVATION_TTL_MS } from '../domain/reservation';
import { applyPromo } from '../domain/promo';
import { CheckoutRequest, EventApi, Reservation, ReserveItem } from './eventApi';

export type { ReserveItem, Reservation, CheckoutRequest };

export class ApiError extends Error {
  readonly status: number;
  readonly code: string;

  constructor(status: number, code: string, message: string) {
    super(message);
    this.name = 'ApiError';
    this.status = status;
    this.code = code;
  }
}

interface Session {
  id: string;
  items: ReserveItem[];
  expiresAtMs: number;
}

export class MockApi implements EventApi {
  private sessions = new Map<string, Session>();
  private orders: OrderRecord[] = [];
  private seq = 0;
  private events: EventItem[];
  private now: () => number;

  constructor(events: EventItem[], now: () => number = () => Date.now()) {
    this.events = events;
    this.now = now;
  }

  listEvents(): EventItem[] {
    this.sweep();
    return this.events.map((e) => ({
      ...e,
      ticketTypes: e.ticketTypes.map((t) => ({
        ...t,
        free: this.available(e.id, t.id, ''),
      })),
    }));
  }

  reserve(sessionId: string, items: ReserveItem[]): Reservation {
    this.sweep();
    if (items.length === 0) {
      this.sessions.delete(sessionId);
      const nowMs = this.now();
      return {
        id: '',
        expiresAt: new Date(nowMs).toISOString(),
        serverTime: new Date(nowMs).toISOString(),
      };
    }

    for (const item of items) {
      const avail = this.available(item.eventId, item.ticketTypeId, sessionId);
      if (!Number.isInteger(item.quantity) || item.quantity <= 0) {
        throw new ApiError(409, "INVALID_QUANTITY", "Некорректное количество");
      }
      if (item.quantity > avail) {
        throw new ApiError(409, 'SEATS_UNAVAILABLE', `Доступно мест: ${avail}`);
      }
    }

    const nowMs = this.now();
    const existing = this.sessions.get(sessionId);
    const session: Session = existing
      ? { ...existing, items: [...items] }
      : {
          id: `res-${++this.seq}`,
          items: [...items],
          expiresAtMs: nowMs + RESERVATION_TTL_MS,
        };

    this.sessions.set(sessionId, session);
    return this.toReservation(session);
  }

  getReservation(sessionId: string): Reservation {
    this.sweep();
    const session = this.sessions.get(sessionId);
    if (!session) {
      throw new ApiError(410, 'RESERVATION_EXPIRED', 'Время брони истекло');
    }
    return this.toReservation(session);
  }

  release(sessionId: string): void {
    this.sessions.delete(sessionId);
  }

  checkout(req: CheckoutRequest): OrderRecord {
    this.sweep();
    const session = this.sessions.get(req.sessionId);
    if (!session || session.items.length === 0) {
      throw new ApiError(410, 'RESERVATION_EXPIRED', 'Время брони истекло, оформите корзину заново');
    }

    const orderId = `ord-${++this.seq}`;
    const createdAt = new Date(this.now()).toISOString();
    const tickets: IssuedTicket[] = [];
    let subtotalMinor = 0;

    for (const item of session.items) {
      const ev = this.events.find((e) => e.id === item.eventId);
      const tt = this.findType(item.eventId, item.ticketTypeId);
      if (!ev) {
        throw new ApiError(404, 'EVENT_NOT_FOUND', 'Событие не найдено');
      }
      tt.free = Math.max(0, tt.free - item.quantity);
      subtotalMinor += tt.priceMinor * item.quantity;

      for (let i = 0; i < item.quantity; i++) {
        const ticketId = `tkt-${++this.seq}`;
        tickets.push({
          id: ticketId,
          orderId,
          eventId: ev.id,
          eventTitle: ev.title,
          eventDate: ev.date,
          venue: ev.venue,
          ticketTypeId: tt.id,
          ticketName: tt.name,
          unitPriceMinor: tt.priceMinor,
          qrPayload: `EVENTPASS|${orderId}|${ticketId}|${ev.id}`,
          status: 'Valid',
        });
      }
    }

    const promo = req.promoCode ? applyPromo(req.promoCode, subtotalMinor) : null;
    const discountMinor = promo && promo.ok ? promo.discountMinor : 0;
    const totalMinor = Math.max(0, subtotalMinor - discountMinor);

    const record: OrderRecord = {
      id: orderId,
      userId: req.userId,
      createdAt,
      subtotalMinor,
      discountMinor,
      totalMinor,
      promoCode: promo && promo.ok ? promo.code : '',
      emailSentTo: req.email,
      tickets,
    };

    this.orders.unshift(record);
    this.sessions.delete(req.sessionId);
    return record;
  }

  listOrders(userId: string): OrderRecord[] {
    return this.orders.filter((o) => o.userId === userId);
  }

  private toReservation(s: Session): Reservation {
    return {
      id: s.id,
      expiresAt: new Date(s.expiresAtMs).toISOString(),
      serverTime: new Date(this.now()).toISOString(),
    };
  }

  private sweep(): void {
    const nowMs = this.now();
    for (const [key, session] of this.sessions.entries()) {
      if (session.expiresAtMs <= nowMs) {
        this.sessions.delete(key);
      }
    }
  }

  private findType(eventId: string, ticketTypeId: string) {
    const ev = this.events.find((e) => e.id === eventId);
    const tt = ev?.ticketTypes.find((t) => t.id === ticketTypeId);
    if (!tt) {
      throw new ApiError(404, 'TICKET_TYPE_NOT_FOUND', 'Тип билета не найден');
    }
    return tt;
  }

  private available(eventId: string, ticketTypeId: string, exceptSession: string): number {
    const tt = this.findType(eventId, ticketTypeId);
    let held = 0;
    for (const [sid, session] of this.sessions.entries()) {
      if (sid === exceptSession) continue;
      for (const item of session.items) {
        if (item.eventId === eventId && item.ticketTypeId === ticketTypeId) {
          held += item.quantity;
        }
      }
    }
    return Math.max(0, tt.free - held);
  }
}
