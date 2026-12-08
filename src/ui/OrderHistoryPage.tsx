import React from 'react';
import { OrderRecord } from '../domain/types';
import { QrTicketView } from './QrTicketView';

interface Props {
  orders: OrderRecord[];
}

export function OrderHistoryPage({ orders }: Props) {
  if (orders.length === 0) {
    return <p>История покупок пока пуста.</p>;
  }

  return (
    <section aria-label="История покупок">
      <h2>Мои заказы и билеты</h2>
      {orders.map((order) => (
        <div key={order.id} style={{ marginBottom: 20 }}>
          <h3>
            Заказ № {order.id} от {new Date(order.createdAt).toLocaleString('ru-RU')}
          </h3>
          <p>
            Итого: {(order.totalMinor / 100).toFixed(2)} BYN
            {order.promoCode ? ` (промокод ${order.promoCode})` : ''} · чек отправлен на {order.emailSentTo}
          </p>
          {order.tickets.map((t) => (
            <QrTicketView key={t.id} ticket={t} />
          ))}
        </div>
      ))}
    </section>
  );
}
