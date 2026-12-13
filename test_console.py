"""Smoke-test the compiled console program against a fresh temporary SQLite file."""

import sqlite3
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    program = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as directory:
        def run(commands):
            return subprocess.run(
                [program], cwd=directory, input=commands, text=True,
                capture_output=True, check=True, timeout=10,
            )

        result = run("1\ny\n4\nAlex O'Neil\nR001\n5\nR001\n0\n35\n80\n99\n100\n2\n3\n6\n")
        assert "Alex O'Neil" in result.stdout and not result.stderr, result
        run("5\nR001\n20\n101\n6\n")
        run("5\nR001\n10\n22x\n6\n")
        run("5\nunknown\n20\n20\n20\n20\n20\n6\n")
        run("1\nn\n6\n")
        db = sqlite3.connect(Path(directory) / "test.db")
        try:
            assert db.execute("SELECT name, roll_no FROM student").fetchall() == [("Alex O'Neil", "R001")]
            assert db.execute("SELECT mark FROM marks ORDER BY id").fetchall() == [(0,), (35,), (80,), (99,), (100,)]
        finally:
            db.close()
    print("Student records, marks, invalid input and cancellation passed.")


if __name__ == "__main__":
    main()
