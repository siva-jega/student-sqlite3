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

## Limitations

SQL statements are built by string concatenation, so input isn't sanitised. Prepared statements (`sqlite3_prepare_v2` with `sqlite3_bind_text`) are the right fix. This is a learning project, not for untrusted input.
