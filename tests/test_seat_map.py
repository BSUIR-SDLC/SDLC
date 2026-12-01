"""REQ-FUNC-003: схема зала со статусами мест."""
import unittest
from datetime import timedelta

from easyticket import reservations as rs
from tests.helpers import NOW, add_event, add_hall, days, make_db


class SeatMapTests(unittest.TestCase):
    def setUp(self):
        self.db = make_db()
        self.hall = add_hall(self.db, vip=2, parter=3)
        self.ev = add_event(self.db, self.hall, "Лебединое озеро", "Балет", days(3), prices={"VIP": 70, "Партер": 25})

    def seats(self, cart_id=None):
        return rs.seat_map(self.db, self.ev, NOW, cart_id)["seats"]

    def seat_id(self, row, number):
        return next(s["id"] for s in self.seats() if s["row"] == row and s["number"] == number)

    def test_every_seat_has_row_number_price_and_status(self):
        seats = self.seats()
        self.assertEqual(len(seats), 5)
        for s in seats:
            self.assertEqual(s["status"], rs.FREE)
            self.assertEqual(s["status_label"], "Свободно")
        vip = [s for s in seats if s["category"] == "VIP"]
        self.assertEqual({s["price"] for s in vip}, {70.0})
        self.assertEqual({s["row"] for s in vip}, {"1"})

    def test_reserved_seat_is_marked(self):
        sid = self.seat_id("2", 1)
        rs.add_to_cart(self.db, self.ev, [sid], "cart-a", NOW)
        seat = next(s for s in self.seats() if s["id"] == sid)
        self.assertEqual(seat["status"], rs.RESERVED)
        self.assertEqual(seat["status_label"], "Забронировано")

    def test_sold_seat_is_marked(self):
        sid = self.seat_id("1", 1)
        with self.db.transaction():
            self.db.execute("INSERT INTO seat_holds (event_id, seat_id, cart_id, expires_at, status) VALUES (?, ?, 'x', '2099-01-01T00:00:00', 'sold')",
                            (self.ev, sid))
        seat = next(s for s in self.seats() if s["id"] == sid)
        self.assertEqual(seat["status"], rs.SOLD)
        self.assertEqual(seat["status_label"], "Продано")

    def test_counts(self):
        rs.add_to_cart(self.db, self.ev, [self.seat_id("1", 1), self.seat_id("1", 2)], "cart-a", NOW)
        counts = rs.seat_map(self.db, self.ev, NOW)["counts"]
        self.assertEqual(counts, {"free": 3, "reserved": 2, "sold": 0})

    def test_own_seats_are_flagged_only_for_own_cart(self):
        sid = self.seat_id("1", 1)
        rs.add_to_cart(self.db, self.ev, [sid], "cart-a", NOW)
        mine = [s["id"] for s in self.seats("cart-a") if s["mine"]]
        other = [s["id"] for s in self.seats("cart-b") if s["mine"]]
        self.assertEqual(mine, [sid])
        self.assertEqual(other, [])

    def test_reservation_is_per_event(self):
        other = add_event(self.db, self.hall, "Травиата", "Опера", days(5), prices={"VIP": 90, "Партер": 60})
        sid = self.seat_id("1", 1)
        rs.add_to_cart(self.db, self.ev, [sid], "cart-a", NOW)
        seat = next(s for s in rs.seat_map(self.db, other, NOW)["seats"] if s["id"] == sid)
        self.assertEqual(seat["status"], rs.FREE)

    def test_map_of_hidden_or_started_event_is_unavailable(self):
        draft = add_event(self.db, self.hall, "Черновик", "Балет", days(3), status="draft")
        started = add_event(self.db, self.hall, "Началось", "Балет", NOW - timedelta(hours=1))
        for ev in (draft, started, 9999):
            with self.assertRaises(rs.EventNotAvailable):
                rs.seat_map(self.db, ev, NOW)

    def test_expired_hold_is_shown_as_free(self):
        sid = self.seat_id("1", 1)
        rs.add_to_cart(self.db, self.ev, [sid], "cart-a", NOW)
        later = NOW + timedelta(minutes=10, seconds=1)
        seat = next(s for s in rs.seat_map(self.db, self.ev, later)["seats"] if s["id"] == sid)
        self.assertEqual(seat["status"], rs.FREE)


if __name__ == "__main__":
    unittest.main()
