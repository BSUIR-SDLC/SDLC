"""Схема зала, корзина и временная бронь мест (REQ-FUNC-003, 004, 005; UC-02, UC-03, UC-13).

Защита от двойной продажи выполняется базой данных: UNIQUE (event_id, seat_id) в таблице
seat_holds (ADR-0002, SDD DV-007, DV-009). Просроченные брони удаляются лениво при каждом
обращении к схеме зала и корзине, а также функцией release_expired (фоновая задача).
"""
import secrets
from datetime import datetime, timedelta
from typing import Iterable, Optional

from .catalog import ISO

MAX_SEATS = 10        # REQ-FUNC-004: не более 10 мест в корзине
HOLD_MINUTES = 10     # REQ-FUNC-005: бронь действует 10 минут

FREE, RESERVED, SOLD = "free", "reserved", "sold"
STATUS_LABELS = {FREE: "Свободно", RESERVED: "Забронировано", SOLD: "Продано"}


class ReservationError(Exception):
    """Базовая ошибка бронирования."""
    http_status = 400


class EventNotAvailable(ReservationError):
    """Мероприятие не найдено, не активно или уже началось."""
    http_status = 404


class SeatUnavailable(ReservationError):
    """Место занято другим покупателем (бронь или продажа)."""
    http_status = 409


class CartLimitExceeded(ReservationError):
    """В корзине больше 10 мест."""
    http_status = 422


class InvalidSeat(ReservationError):
    """Место не принадлежит залу мероприятия или передан пустой список."""
    http_status = 422


class CartConflict(ReservationError):
    """Корзина относится к другому мероприятию."""
    http_status = 409


def new_cart_id() -> str:
    """Случайный идентификатор корзины (128 бит); служит «ключом доступа» покупателя без регистрации."""
    return secrets.token_urlsafe(16)


def _fmt(value: datetime) -> str:
    return value.strftime(ISO)


def release_expired(db, now: datetime) -> int:
    """UC-13: удаляет просроченные брони, возвращает число освобождённых мест."""
    with db.transaction():
        cur = db.execute("DELETE FROM seat_holds WHERE status = 'active' AND expires_at <= ?", (_fmt(now),))
        return cur.rowcount


def _event(db, event_id: int, now: datetime) -> dict:
    ev = db.fetchone("SELECT id, hall_id, title, starts_at, status FROM events WHERE id = ?", (event_id,))
    if ev is None or ev["status"] != "active" or ev["starts_at"] <= _fmt(now):
        raise EventNotAvailable("Мероприятие не найдено или продажа закрыта")
    return ev


def seat_map(db, event_id: int, now: datetime, cart_id: Optional[str] = None) -> dict:
    """REQ-FUNC-003: все места зала со статусом, рядом, номером и ценой.

    Свои места (по cart_id) помечаются mine=True, чтобы интерфейс показал их в корзине.
    """
    ev = _event(db, event_id, now)
    release_expired(db, now)
    rows = db.fetchall(
        """SELECT s.id, s.row_label, s.number, s.category, p.price_byn,
                  h.status AS hold_status, h.cart_id AS hold_cart
           FROM seats s
           LEFT JOIN event_prices p ON p.event_id = ? AND p.category = s.category
           LEFT JOIN seat_holds h ON h.event_id = ? AND h.seat_id = s.id
           WHERE s.hall_id = ?
           ORDER BY CAST(s.row_label AS INTEGER), s.row_label, s.number""",
        (event_id, event_id, ev["hall_id"]),
    )
    seats = []
    for r in rows:
        if r["hold_status"] == "sold":
            status = SOLD
        elif r["hold_status"] == "active":
            status = RESERVED
        else:
            status = FREE
        seats.append({
            "id": r["id"], "row": r["row_label"], "number": r["number"], "category": r["category"],
            "price": float(r["price_byn"]) if r["price_byn"] is not None else None,
            "status": status, "status_label": STATUS_LABELS[status],
            "mine": bool(cart_id) and r["hold_cart"] == cart_id and status == RESERVED,
        })
    counts = {s: sum(1 for x in seats if x["status"] == s) for s in (FREE, RESERVED, SOLD)}
    return {"event_id": event_id, "title": ev["title"], "seats": seats, "counts": counts}


def get_cart(db, cart_id: str, now: datetime) -> dict:
    """REQ-FUNC-004: состав корзины, итоговая сумма и оставшееся время брони."""
    release_expired(db, now)
    rows = db.fetchall(
        """SELECT h.event_id, h.seat_id, h.expires_at, s.row_label, s.number, s.category, p.price_byn
           FROM seat_holds h
           JOIN seats s ON s.id = h.seat_id
           LEFT JOIN event_prices p ON p.event_id = h.event_id AND p.category = s.category
           WHERE h.cart_id = ? AND h.status = 'active'
           ORDER BY CAST(s.row_label AS INTEGER), s.row_label, s.number""",
        (cart_id,),
    )
    if not rows:
        return {"cart_id": cart_id, "event_id": None, "items": [], "total": 0.0, "expires_at": None, "seconds_left": 0}
    expires = datetime.strptime(rows[0]["expires_at"], ISO)
    items = [{"seat_id": r["seat_id"], "row": r["row_label"], "number": r["number"],
              "category": r["category"], "price": float(r["price_byn"] or 0)} for r in rows]
    return {
        "cart_id": cart_id,
        "event_id": rows[0]["event_id"],
        "items": items,
        "total": round(sum(i["price"] for i in items), 2),
        "expires_at": rows[0]["expires_at"],
        "seconds_left": max(0, int((expires - now).total_seconds())),
    }


def add_to_cart(db, event_id: int, seat_ids: Iterable[int], cart_id: Optional[str], now: datetime) -> dict:
    """UC-03: атомарно бронирует места. Если хотя бы одно место недоступно, не бронируется ни одно.

    Время брони общее для корзины: отсчёт идёт с добавления первого места.
    """
    ids = list(dict.fromkeys(seat_ids))  # без дублей, порядок сохраняется
    if not ids:
        raise InvalidSeat("Не выбрано ни одного места")
    ev = _event(db, event_id, now)
    cart_id = cart_id or new_cart_id()
    valid = {r["id"] for r in db.fetchall("SELECT id FROM seats WHERE hall_id = ?", (ev["hall_id"],))}
    if any(i not in valid for i in ids):
        raise InvalidSeat("Место не принадлежит залу мероприятия")

    try:
        with db.transaction():
            db.execute("DELETE FROM seat_holds WHERE status = 'active' AND expires_at <= ?", (_fmt(now),))
            mine = db.fetchall("SELECT seat_id, event_id, expires_at FROM seat_holds WHERE cart_id = ? AND status = 'active'", (cart_id,))
            if mine and mine[0]["event_id"] != event_id:
                raise CartConflict("В корзине уже есть места другого мероприятия")
            have = {r["seat_id"] for r in mine}
            new = [i for i in ids if i not in have]
            if len(have) + len(new) > MAX_SEATS:
                raise CartLimitExceeded(f"В корзине не может быть более {MAX_SEATS} мест")
            expires = mine[0]["expires_at"] if mine else _fmt(now + timedelta(minutes=HOLD_MINUTES))
            for seat_id in new:
                db.execute(
                    "INSERT INTO seat_holds (event_id, seat_id, cart_id, expires_at, status) VALUES (?, ?, ?, ?, 'active')",
                    (event_id, seat_id, cart_id, expires))
    except db.integrity_error:
        raise SeatUnavailable("Место уже занято другим покупателем")
    return get_cart(db, cart_id, now)


def remove_from_cart(db, cart_id: str, seat_id: int, now: datetime) -> dict:
    """UC-03, поток A2: место убирается из корзины и становится свободным."""
    with db.transaction():
        db.execute("DELETE FROM seat_holds WHERE cart_id = ? AND seat_id = ? AND status = 'active'", (cart_id, seat_id))
    return get_cart(db, cart_id, now)
