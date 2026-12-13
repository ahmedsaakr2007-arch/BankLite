#!/usr/bin/env python3
"""Tests for BankLite. Builds banklite.cpp and drives the real command line.

Run:  python3 tests/test_banklite.py
"""
import os
import shutil
import subprocess
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SOURCE = os.path.join(ROOT, "banklite.cpp")
DB = "banklite.db"


def build(target):
    subprocess.run(
        ["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-o", target, SOURCE],
        check=True,
    )


class BankLite(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix="banklite-tests-")
        cls.binary = os.path.join(cls.tmp, "banklite")
        build(cls.binary)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def setUp(self):
        self.dir = tempfile.mkdtemp(dir=self.tmp)
        self.db = os.path.join(self.dir, DB)

    def cli(self, *args):
        proc = subprocess.run(
            [self.binary, *args], cwd=self.dir, capture_output=True, text=True
        )
        return proc.returncode, proc.stdout

    def read_db(self):
        if not os.path.exists(self.db):
            return ""
        with open(self.db, encoding="utf-8") as handle:
            return handle.read()

    def write_db(self, text):
        with open(self.db, "w", encoding="utf-8") as handle:
            handle.write(text)

    def test_ten_plus_twenty_cents_is_exactly_thirty(self):
        self.cli("open", "Ahmed", "0.10")
        code, out = self.cli("deposit", "1001", "0.20")
        self.assertEqual(code, 0)
        self.assertIn("Balance: 0.30", out)
        self.assertNotIn("0.30000000000000004", out)
        self.assertIn("|0.30", self.read_db())

    def test_three_decimals_are_refused_not_silently_rounded(self):
        self.cli("open", "Ahmed", "10")
        code, out = self.cli("deposit", "1001", "0.005")
        self.assertEqual(code, 1)
        self.assertIn("is not an amount", out)
        self.assertIn("|10.00", self.read_db())

    def test_large_amount_stays_exact(self):
        self.cli("open", "Ahmed", "9999999999.99")
        code, out = self.cli("list")
        self.assertEqual(code, 0)
        self.assertIn("9999999999.99", out)

    def test_balance_cannot_pass_the_maximum(self):
        self.cli("open", "Ahmed", "9999999999.99")
        code, out = self.cli("deposit", "1001", "9999999999")
        self.assertEqual(code, 0)
        self.assertIn("would pass", out)
        self.assertIn("9999999999.99", self.read_db())

    def test_open_with_a_minus_sign_is_refused(self):
        code, out = self.cli("open", "Ahmed", "-5")
        self.assertEqual(code, 1)
        self.assertIn("is not an amount", out)
        self.assertNotIn("Ahmed", self.read_db())
        self.assertIn("No accounts yet", self.cli("list")[1])

    def test_withdrawing_more_than_the_balance_is_refused(self):
        self.cli("open", "Ahmed", "100")
        code, out = self.cli("withdraw", "1001", "100.01")
        self.assertEqual(code, 0)
        self.assertIn("Refused: withdrawal of 100.01 is more than the balance of 100.00", out)
        self.assertIn("|100.00", self.read_db())
        self.assertIn("refused withdrawal 100.01", self.read_db())

    def test_withdrawing_the_whole_balance_leaves_zero_not_negative(self):
        self.cli("open", "Ahmed", "100")
        code, out = self.cli("withdraw", "1001", "100")
        self.assertEqual(code, 0)
        self.assertIn("Balance: 0.00", out)
        self.assertIn("|0.00", self.read_db())

    def test_non_numeric_amount_is_refused_without_crashing(self):
        self.cli("open", "Ahmed", "50")
        for bad in ("abc", "12abc", "1.2.3", "", " ", "1e3", "+5", "--5"):
            code, out = self.cli("deposit", "1001", bad)
            self.assertEqual(code, 1, msg=f"amount {bad!r} should be refused")
            self.assertIn("is not an amount", out, msg=f"amount {bad!r}")
            self.assertNotIn("terminate", out)
        self.assertIn("|50.00", self.read_db())

    def test_non_numeric_account_id_is_refused_without_crashing(self):
        self.cli("open", "Ahmed", "50")
        for bad in ("abc", "10.5", "-1", "1001x"):
            code, out = self.cli("deposit", bad, "10")
            self.assertEqual(code, 1, msg=f"id {bad!r} should be refused")
            self.assertIn("is not an account ID", out, msg=f"id {bad!r}")
        self.assertIn("|50.00", self.read_db())

    def test_missing_arguments_print_usage(self):
        code, out = self.cli("open", "Ahmed")
        self.assertEqual(code, 1)
        self.assertIn("Usage: open <name> <amount>", out)

    def test_unknown_command(self):
        code, out = self.cli("frobnicate")
        self.assertEqual(code, 1)
        self.assertIn("Unknown command: frobnicate", out)

    def test_name_with_the_field_separator_is_refused(self):
        code, out = self.cli("open", "Ah|med", "10")
        self.assertEqual(code, 1)
        self.assertIn("Refused", out)
        self.assertEqual(self.read_db(), "")

    def test_deposit_of_zero_is_refused(self):
        self.cli("open", "Ahmed", "10")
        code, out = self.cli("deposit", "1001", "0")
        self.assertEqual(code, 0)
        self.assertIn("amount must be more than 0.00", out)
        self.assertIn("|10.00", self.read_db())

    def test_read_only_commands_do_not_touch_the_file(self):
        self.cli("open", "Ahmed", "10")
        before = self.read_db()
        stamp = os.stat(self.db).st_mtime_ns
        self.cli("list")
        self.cli("show", "1001")
        self.cli("help")
        self.assertEqual(before, self.read_db())
        self.assertEqual(stamp, os.stat(self.db).st_mtime_ns)

    def test_no_temporary_file_is_left_behind(self):
        self.cli("open", "Ahmed", "10")
        self.cli("deposit", "1001", "5")
        self.assertFalse(os.path.exists(self.db + ".tmp"))

    def test_a_failed_write_leaves_the_old_file_intact(self):
        self.cli("open", "Ahmed", "10")
        before = self.read_db()
        os.chmod(self.dir, 0o555)
        try:
            code, out = self.cli("deposit", "1001", "5")
        finally:
            os.chmod(self.dir, 0o755)
        if os.geteuid() == 0:
            self.skipTest("running as root, permissions are not enforced")
        self.assertEqual(code, 1)
        self.assertIn("left as it was", out)
        self.assertEqual(before, self.read_db())

    def test_history_and_accounts_survive_a_restart(self):
        self.cli("open", "Ahmed", "500")
        self.cli("deposit", "1001", "250")
        self.cli("withdraw", "1001", "100")
        code, out = self.cli("show", "1001")
        self.assertEqual(code, 0)
        self.assertIn("balance: 650.00", out)
        self.assertIn("account opened with 500.00", out)
        self.assertIn("deposit +250.00", out)
        self.assertIn("withdraw -100.00", out)

    def test_second_account_gets_the_next_id(self):
        self.cli("open", "Ahmed", "10")
        code, out = self.cli("open", "Mona", "20")
        self.assertIn("ID: 1002", out)
        listing = self.cli("list")[1]
        self.assertIn("Ahmed", listing)
        self.assertIn("Mona", listing)

    def test_old_style_float_line_still_loads(self):
        self.write_db("1001|Ahmed|650.5\n  account opened with 500.00\n.\n")
        code, out = self.cli("list")
        self.assertEqual(code, 0)
        self.assertIn("650.50", out)

    def test_old_style_scientific_notation_still_loads(self):
        self.write_db("1001|Ahmed|1e+06\n.\n")
        code, out = self.cli("list")
        self.assertEqual(code, 0)
        self.assertIn("1000000.00", out)

    def test_a_corrupt_line_does_not_wipe_the_other_accounts(self):
        self.write_db(
            "1001|Ahmed|100.00\n.\n"
            "not an account line\n"
            "1002|Mona|abc\n.\n"
            "1003|Samir|25.00\n.\n"
        )
        code, out = self.cli("list")
        self.assertEqual(code, 0)
        self.assertIn("Ahmed", out)
        self.assertIn("Samir", out)
        self.assertNotIn("Mona", out)
        self.cli("deposit", "1001", "1")
        self.assertIn("1003|Samir|25.00", self.read_db())

    def test_unreadable_file_is_not_overwritten(self):
        self.cli("open", "Ahmed", "10")
        before = self.read_db()
        os.chmod(self.db, 0o000)
        try:
            code, out = self.cli("deposit", "1001", "5")
        finally:
            os.chmod(self.db, 0o644)
        if os.geteuid() == 0:
            self.skipTest("running as root, permissions are not enforced")
        self.assertEqual(code, 1)
        self.assertIn("could not be read", out)
        self.assertEqual(before, self.read_db())


if __name__ == "__main__":
    unittest.main(verbosity=2)
