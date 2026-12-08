import React, { useEffect, useMemo, useState } from 'react';
import { EVENTS } from '../data/events';
import { ApiError, MockApi } from '../api/mockApi';
import { EventApi } from '../api/eventApi';
import { Cart, CartError, CartItemInput, Filters, OrderRecord, UserSession } from '../domain/types';
import { emptyFilters, uniqueCities, validateFilters } from '../domain/catalog';
import { addItem, removeItem, setQuantity } from '../domain/cart';
import { clockOffsetMs, isExpired, remainingMs } from '../domain/reservation';
import { loginVisitor } from '../domain/auth';
import { FilterPanel } from './FilterPanel';
import { CatalogPage } from './CatalogPage';
import { CartPanel } from './CartPanel';
import { OrderHistoryPage } from './OrderHistoryPage';
import { useCountdown } from './hooks';

interface Props {
  api?: EventApi;
  sessionId?: string;
}

export function App({ api: externalApi, sessionId = 'visitor-1' }: Props) {
  const api = useMemo(() => externalApi ?? new MockApi(EVENTS), [externalApi]);
  const [tab, setTab] = useState<'catalog' | 'orders'>('catalog');
  const [filters, setFilters] = useState<Filters>(emptyFilters);
  const [cart, setCart] = useState<Cart>({ lines: [] });
  const [reservation, setReservation] = useState<{ expiresAt: string; serverTime: string } | null>(null);
  const [offsetMs, setOffsetMs] = useState(0);
  const [message, setMessage] = useState<string | null>(null);
  const [version, setVersion] = useState(0);

  const [user, setUser] = useState<UserSession | null>(null);
  const [emailInput, setEmailInput] = useState('visitor@eventpass.by');
  const [passInput, setPassInput] = useState('1234');
  const [orders, setOrders] = useState<OrderRecord[]>([]);

  const nowMs = useCountdown(Boolean(reservation));
  const events = useMemo(() => api.listEvents(), [api, version]);
  const cities = useMemo(() => uniqueCities(events), [events]);
  const filterError = validateFilters(filters);

  useEffect(() => {
    if (!reservation) return;
    if (isExpired(reservation, nowMs, offsetMs)) {
      api.release(sessionId);
      setCart({ lines: [] });
      setReservation(null);
      setMessage('Время брони истекло, корзина очищена');
      setVersion((v) => v + 1);
    }
  }, [reservation, nowMs, offsetMs, api, sessionId]);

  const syncReservation = (nextCart: Cart) => {
    const res = api.reserve(
      sessionId,
      nextCart.lines.map((l) => ({
        eventId: l.eventId,
        ticketTypeId: l.ticketTypeId,
        quantity: l.quantity,
      })),
    );
    if (nextCart.lines.length === 0) {
      setReservation(null);
    } else {
      setReservation(res);
      setOffsetMs(clockOffsetMs(res, Date.now()));
    }
    setCart(nextCart);
    setVersion((v) => v + 1);
  };

  const handleAdd = (item: CartItemInput) => {
    setMessage(null);
    try {
      const next = addItem(cart, item, 1);
      syncReservation(next);
    } catch (e) {
      if (e instanceof CartError || e instanceof ApiError) {
        setMessage(e.message);
      }
    }
  };

  const handleQuantity = (eventId: string, ticketTypeId: string, qty: number) => {
    setMessage(null);
    try {
      const next = setQuantity(cart, eventId, ticketTypeId, qty);
      syncReservation(next);
    } catch (e) {
      if (e instanceof CartError || e instanceof ApiError) {
        setMessage(e.message);
      }
    }
  };

  const handleRemove = (eventId: string, ticketTypeId: string) => {
    setMessage(null);
    const next = removeItem(cart, eventId, ticketTypeId);
    syncReservation(next);
  };

  const handleLogin = (e: React.FormEvent) => {
    e.preventDefault();
    setMessage(null);
    try {
      const session = loginVisitor(emailInput, passInput);
      setUser(session);
      setOrders(api.listOrders(session.userId));
    } catch (err) {
      if (err instanceof Error) setMessage(err.message);
    }
  };

  const handleCheckout = (promoCode: string) => {
    setMessage(null);
    if (!user) {
      setMessage('Для оформления заказа выполните вход в систему');
      return;
    }
    try {
      const order = api.checkout({
        sessionId,
        userId: user.userId,
        email: user.email,
        promoCode,
      });
      setCart({ lines: [] });
      setReservation(null);
      setOrders(api.listOrders(user.userId));
      setVersion((v) => v + 1);
      setTab('orders');
      setMessage(`Заказ ${order.id} оформлен! Билеты отправлены на ${order.emailSentTo}`);
    } catch (err) {
      if (err instanceof ApiError && err.status === 410) {
        setCart({ lines: [] });
        setReservation(null);
      }
      if (err instanceof Error) setMessage(err.message);
    }
  };

  const rem = reservation ? remainingMs(reservation, nowMs, offsetMs) : 0;

  return (
    <main>
      <header style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: 16 }}>
        <div>
          <h1 style={{ margin: 0 }}>EventPass — Афиша событий</h1>
          <nav style={{ marginTop: 8, display: 'flex', gap: 8 }}>
            <button type="button" onClick={() => setTab('catalog')}>
              Каталог
            </button>
            <button type="button" onClick={() => setTab('orders')}>
              Мои билеты ({orders.length})
            </button>
          </nav>
        </div>

        <div>
          {user ? (
            <div>
              <span>Посетитель: <strong>{user.email}</strong> </span>
              <button type="button" onClick={() => setUser(null)}>
                Выйти
              </button>
            </div>
          ) : (
            <form onSubmit={handleLogin} style={{ display: 'flex', gap: 6 }}>
              <input
                type="email"
                aria-label="E-mail"
                value={emailInput}
                onChange={(e) => setEmailInput(e.target.value)}
              />
              <input
                type="password"
                aria-label="Пароль"
                value={passInput}
                onChange={(e) => setPassInput(e.target.value)}
              />
              <button type="submit">Войти</button>
            </form>
          )}
        </div>
      </header>

      {message && <p role="alert">{message}</p>}

      {tab === 'catalog' ? (
        <>
          <FilterPanel
            filters={filters}
            cities={cities}
            error={filterError}
            onChange={setFilters}
          />
          <CatalogPage
            events={events}
            filters={filters}
            onFiltersChange={setFilters}
            onAdd={handleAdd}
          />
          <CartPanel
            cart={cart}
            remainingMs={rem}
            onQuantity={handleQuantity}
            onRemove={handleRemove}
            onCheckout={handleCheckout}
          />
        </>
      ) : (
        <OrderHistoryPage orders={orders} />
      )}
    </main>
  );
}
