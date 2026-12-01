"""REQ-FUNC-005: временная бронь на 10 минут, освобождение, защита от двойной брони."""
import unittest
from datetime import timedelta

from easyticket import reservations as rs
from tests.helpers import NOW, add_event, add_hall, days, make_db


class ReservationTests(unittest.TestCase):
    def setUp(self):
        self.db = make_db()
        self.hall = add_hall(self.db, vip=2, parter=3)
        self.ev = add_event(self.db, self.hall, "Лебединое озеро", "Балет", days(3), prices={"VIP": 70, "Партер": 25})
        self.ids = {(s["row"], s["number"]): s["id"] for s in rs.seat_map(self.db, self.ev, NOW)["seats"]}

    def add(self, seats, cart, now=NOW):
        return rs.add_to_cart(self.db, self.ev, [self.ids[s] for s in seats], cart, now)

    # критерий 1-3: статус, блокировка для других, таймер
    def test_timer_shows_ten_minutes(self):
        cart = self.add([("1", 1)], "a")
        self.assertEqual(cart["seconds_left"], 600)
        self.assertEqual(cart["expires_at"], (NOW + timedelta(minutes=10)).strftime("%Y-%m-%dT%H:%M:%S"))

    def test_timer_counts_down(self):
        self.add([("1", 1)], "a")
        self.assertEqual(rs.get_cart(self.db, "a", NOW + timedelta(minutes=4))["seconds_left"], 360)

    def test_other_buyer_cannot_take_reserved_seat(self):
        self.add([("1", 1)], "a")
        with self.assertRaises(rs.SeatUnavailable) as ctx:
            self.add([("1", 1)], "b")
        self.assertEqual(ctx.exception.http_status, 409)

    def test_sold_seat_cannot_be_taken(self):
        with self.db.transaction():
            self.db.execute("INSERT INTO seat_holds (event_id, seat_id, cart_id, expires_at, status) VALUES (?, ?, 'x', '2099-01-01T00:00:00', 'sold')",
                            (self.ev, self.ids[("1", 1)]))
        with self.assertRaises(rs.SeatUnavailable):
            self.add([("1", 1)], "b")

    # атомарность: одно занятое место отменяет всю операцию
    def test_conflict_reserves_nothing(self):
        self.add([("1", 2)], "a")
        with self.assertRaises(rs.SeatUnavailable):
            self.add([("1", 1), ("1", 2), ("2", 1)], "b")
        self.assertEqual(rs.get_cart(self.db, "b", NOW)["items"], [])
        free = rs.seat_map(self.db, self.ev, NOW)["counts"]["free"]
        self.assertEqual(free, 4)

    # критерий 4: через 10 минут места свободны, корзина пуста
    def test_hold_expires_after_ten_minutes(self):
        self.add([("1", 1), ("1", 2)], "a")
        later = NOW + timedelta(minutes=10)
        cart = rs.get_cart(self.db, "a", later)
        self.assertEqual(cart["items"], [])
        self.assertEqual(rs.seat_map(self.db, self.ev, later)["counts"]["free"], 5)

    def test_hold_still_active_one_second_before_expiry(self):
        self.add([("1", 1)], "a")
        almost = NOW + timedelta(minutes=9, seconds=59)
        self.assertEqual(len(rs.get_cart(self.db, "a", almost)["items"]), 1)

    def test_expired_seat_can_be_reserved_by_other_buyer(self):
        self.add([("1", 1)], "a")
        later = NOW + timedelta(minutes=11)
        cart = self.add([("1", 1)], "b", now=later)
        self.assertEqual(len(cart["items"]), 1)
        self.assertEqual(cart["seconds_left"], 600)

    def test_ttl_is_shared_by_whole_cart(self):
        self.add([("1", 1)], "a")
        later = NOW + timedelta(minutes=6)
        cart = self.add([("1", 2)], "a", now=later)
        self.assertEqual(cart["seconds_left"], 240)  # отсчёт с добавления первого места
        self.assertEqual(len(cart["items"]), 2)

    def test_new_cart_after_expiry_gets_fresh_ttl(self):
        self.add([("1", 1)], "a")
        later = NOW + timedelta(minutes=12)
        cart = self.add([("1", 2)], "a", now=later)
        self.assertEqual((len(cart["items"]), cart["seconds_left"]), (1, 600))

    def test_release_expired_job_returns_count(self):
        self.add([("1", 1), ("1", 2)], "a")
        self.add([("2", 1)], "b", now=NOW + timedelta(minutes=5))
        self.assertEqual(rs.release_expired(self.db, NOW + timedelta(minutes=10)), 2)
        self.assertEqual(len(rs.get_cart(self.db, "b", NOW + timedelta(minutes=10))["items"]), 1)

    def test_release_expired_keeps_sold(self):
        with self.db.transaction():
            self.db.execute("INSERT INTO seat_holds (event_id, seat_id, cart_id, expires_at, status) VALUES (?, ?, 'x', '2000-01-01T00:00:00', 'sold')",
                            (self.ev, self.ids[("1", 1)]))
        self.assertEqual(rs.release_expired(self.db, NOW), 0)

    # критерий 5: двойная бронь запрещена на уровне БД (ADR-0002)
    def test_database_rejects_duplicate_active_hold(self):
        sid = self.ids[("1", 1)]
        self.add([("1", 1)], "a")
        with self.assertRaises(self.db.integrity_error):
            with self.db.transaction():
                self.db.execute("INSERT INTO seat_holds (event_id, seat_id, cart_id, expires_at, status) VALUES (?, ?, 'b', '2099-01-01T00:00:00', 'active')",
                                (self.ev, sid))
        n = self.db.fetchone("SELECT COUNT(*) AS n FROM seat_holds WHERE seat_id = ?", (sid,))["n"]
        self.assertEqual(n, 1)

    def test_two_buyers_race_exactly_one_wins(self):
        results = []
        for cart in ("a", "b"):
            try:
                self.add([("1", 1)], cart)
                results.append("ok")
            except rs.SeatUnavailable:
                results.append("conflict")
        self.assertEqual(sorted(results), ["conflict", "ok"])

    def test_cannot_reserve_after_event_started(self):
        with self.assertRaises(rs.EventNotAvailable):
            rs.add_to_cart(self.db, self.ev, [self.ids[("1", 1)]], "a", days(4))


if __name__ == "__main__":
    unittest.main()
