"""REQ-FUNC-004: корзина (1-10 мест, удаление, итоговая сумма)."""
import unittest

from easyticket import reservations as rs
from tests.helpers import NOW, add_event, add_hall, days, make_db


class CartTests(unittest.TestCase):
    def setUp(self):
        self.db = make_db()
        self.hall = add_hall(self.db, vip=2, parter=12)
        self.ev = add_event(self.db, self.hall, "Лебединое озеро", "Балет", days(3), prices={"VIP": 70, "Партер": 25})
        self.ids = {(s["row"], s["number"]): s["id"] for s in rs.seat_map(self.db, self.ev, NOW)["seats"]}

    def add(self, seats, cart="c1", now=NOW):
        return rs.add_to_cart(self.db, self.ev, [self.ids[s] for s in seats], cart, now)

    def test_item_has_row_number_price(self):
        cart = self.add([("1", 1)])
        self.assertEqual(cart["items"], [{"seat_id": self.ids[("1", 1)], "row": "1", "number": 1, "category": "VIP", "price": 70.0}])

    def test_total_is_recalculated_on_add_and_remove(self):
        self.add([("1", 1)])
        self.assertEqual(self.add([("2", 1), ("2", 2)])["total"], 120.0)
        cart = rs.remove_from_cart(self.db, "c1", self.ids[("1", 1)], NOW)
        self.assertEqual(cart["total"], 50.0)
        self.assertEqual(len(cart["items"]), 2)

    def test_ten_seats_allowed_eleventh_rejected(self):
        self.add([("2", n) for n in range(1, 11)])
        with self.assertRaises(rs.CartLimitExceeded):
            self.add([("2", 11)])
        self.assertEqual(len(rs.get_cart(self.db, "c1", NOW)["items"]), 10)

    def test_limit_counts_existing_and_new_seats_together(self):
        self.add([("2", n) for n in range(1, 8)])
        with self.assertRaises(rs.CartLimitExceeded):
            self.add([("2", 8), ("2", 9), ("2", 10), ("2", 11)])
        self.assertEqual(len(rs.get_cart(self.db, "c1", NOW)["items"]), 7)  # ни одно из новых не добавлено

    def test_adding_same_seat_twice_is_idempotent(self):
        self.add([("1", 1)])
        cart = self.add([("1", 1), ("1", 1)])
        self.assertEqual(len(cart["items"]), 1)

    def test_removed_seat_becomes_free_for_other_buyer(self):
        self.add([("1", 1)], cart="c1")
        rs.remove_from_cart(self.db, "c1", self.ids[("1", 1)], NOW)
        cart = self.add([("1", 1)], cart="c2")
        self.assertEqual(len(cart["items"]), 1)

    def test_remove_does_not_touch_foreign_cart(self):
        self.add([("1", 1)], cart="c1")
        rs.remove_from_cart(self.db, "c2", self.ids[("1", 1)], NOW)
        self.assertEqual(len(rs.get_cart(self.db, "c1", NOW)["items"]), 1)

    def test_empty_selection_rejected(self):
        with self.assertRaises(rs.InvalidSeat):
            rs.add_to_cart(self.db, self.ev, [], "c1", NOW)

    def test_seat_of_other_hall_rejected(self):
        other_hall = add_hall(self.db, vip=1, parter=1)
        foreign = self.db.fetchone("SELECT id FROM seats WHERE hall_id = ?", (other_hall,))["id"]
        with self.assertRaises(rs.InvalidSeat):
            rs.add_to_cart(self.db, self.ev, [foreign], "c1", NOW)

    def test_cart_cannot_mix_events(self):
        other = add_event(self.db, self.hall, "Травиата", "Опера", days(5), prices={"VIP": 90, "Партер": 60})
        self.add([("1", 1)])
        with self.assertRaises(rs.CartConflict):
            rs.add_to_cart(self.db, other, [self.ids[("1", 2)]], "c1", NOW)

    def test_empty_cart(self):
        cart = rs.get_cart(self.db, "nothing", NOW)
        self.assertEqual((cart["items"], cart["total"], cart["seconds_left"]), ([], 0.0, 0))

    def test_new_cart_id_is_generated_and_unique(self):
        a = rs.add_to_cart(self.db, self.ev, [self.ids[("1", 1)]], None, NOW)["cart_id"]
        b = rs.add_to_cart(self.db, self.ev, [self.ids[("1", 2)]], None, NOW)["cart_id"]
        self.assertTrue(a and b and a != b)
        self.assertGreaterEqual(len(a), 20)


if __name__ == "__main__":
    unittest.main()
