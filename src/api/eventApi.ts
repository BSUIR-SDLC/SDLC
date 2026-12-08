import { EventItem, OrderRecord } from '../domain/types';

export interface ReserveItem {
  eventId: string;
  ticketTypeId: string;
  quantity: number;
}

export interface Reservation {
  id: string;
  expiresAt: string;
  serverTime: string;
}

export interface CheckoutRequest {
  sessionId: string;
  userId: string;
  email: string;
  promoCode?: string;
}

export interface EventApi {
  listEvents(): EventItem[];
  reserve(sessionId: string, items: ReserveItem[]): Reservation;
  getReservation(sessionId: string): Reservation;
  release(sessionId: string): void;
  checkout(req: CheckoutRequest): OrderRecord;
  listOrders(userId: string): OrderRecord[];
}
