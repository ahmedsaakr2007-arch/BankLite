# BankLite

Console bank account manager for a single person's accounts: open an account, deposit, withdraw, print a full history. Written as a small C++17 exercise in file storage and money formatting, not as software for real money.

## Build and run

```
g++ -std=c++17 -O2 -o banklite banklite.cpp
./banklite help
```

Single source file, no dependencies.

## Tests

```
python3 tests/test_banklite.py
```

The tests build the program with `g++` and drive the real command line: 22 checks over money precision, refused input, saving and loading.

## Commands

| Command | Arguments | What it does |
|---|---|---|
| `open` | `<name> <amount>` | Opens an account with a first deposit and prints its ID |
| `deposit` | `<id> <amount>` | Adds money and prints the new balance |
| `withdraw` | `<id> <amount>` | Takes money out; refused with the reason when the amount is more than the balance |
| `show` | `<id>` | One account with every line of its history, including refused withdrawals |
| `list` | - | Every account with its balance |
| `help` | - | The command list |

## Worked example

This is the real output of the build above, run in an empty folder:

```
$ ./banklite open "Ahmed Sakr" 500
Account created. ID: 1001  balance: 500.00
$ ./banklite deposit 1001 250
Deposited 250.00 into [1001] Ahmed Sakr. Balance: 750.00
$ ./banklite withdraw 1001 100
Withdrew 100.00 from [1001] Ahmed Sakr. Balance: 650.00
$ ./banklite withdraw 1001 10000
Refused: withdrawal of 10000.00 is more than the balance of 650.00 on [1001] Ahmed Sakr
$ ./banklite show 1001
[1001] Ahmed Sakr  balance: 650.00
   - account opened with 500.00
   - deposit +250.00
   - withdraw -100.00
   - refused withdrawal 10000.00 (over balance)
$ ./banklite list
ID    Name                      Balance
----------------------------------------
1001  Ahmed Sakr                 650.00
```

## Data

Everything is kept in `banklite.db` next to the program, one line per account followed by its history lines. Delete the file to start clean.

The file is written to `banklite.db.tmp` first and then renamed over the old one, so a crash or a full disk cannot leave a half written or empty file. If the data file exists but cannot be read, the program refuses to run and changes nothing. Old files written by earlier versions still load, including balances saved in floating point form such as `650.5` or `1e+06`.

## Money and input

Balances are kept as whole cents in a 64-bit integer, never as `double`, so `0.10` plus `0.20` is exactly `0.30`. Amounts are digits with up to two decimals and no minus sign; anything else is refused with the reason instead of being read as a number. A balance cannot go below zero: a withdrawal larger than the balance is refused and written into the history, and a balance cannot pass `9999999999.99`. Account IDs must be numbers.

## What it does not do

No login, no encryption, no interest, no transfers between accounts, and one file on one machine. It is a learning tool.

## Licence

MIT, in [LICENSE](LICENSE).

## Author

Ahmed Sakr - [GitHub](https://github.com/ahmedsaakr2007-arch) - [LinkedIn](https://www.linkedin.com/in/ahmed-sakr-b8b1473a2)
