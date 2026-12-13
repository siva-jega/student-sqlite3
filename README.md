# student-sqlite3

> **Archived learning project (2020).** Kept for reference; see my [current work](https://github.com/siva-jega).

A small C++ console app that stores students and their marks in SQLite. It was my practice project for the C++ SQLite API (`sqlite3_open`, `sqlite3_exec`, callbacks).

## Build and run

Requires `g++` and the SQLite development headers (`sudo apt-get install libsqlite3-dev` or `brew install sqlite`).

```bash
make            # builds ./main
./main          # creates test.db in the current folder
make clean      # removes object files
```

Choose `1` on first run to create the tables (answer `y`), then add students (`4`) and marks (`5`), and list them (`2`, `3`). Enter `6` or press Ctrl-D to quit.

## Data entry

Names and roll numbers use SQLite bound parameters, so names such as O'Neil work. Enter five whole-number marks from 0 to 100. A transaction saves the whole set together. If the roll number is missing or ambiguous, no marks are saved.

To check the program after building it, run `python3 test_console.py ./main`. The smoke test uses a temporary database.
