#include <iostream>
#include <array>
#include <memory>
#include <sstream>
#include <string>
#include <sqlite3.h>
#include "sqlutils.h"

using namespace std;

void createtables(sqlite3 *db)
{
    /* Create SQL statement */
    const char *student = "CREATE TABLE student("
                          "id      INTEGER PRIMARY KEY   AUTOINCREMENT NOT NULL,"
                          "roll_no CHAR(10)     NOT NULL,"
                          "name    CHAR(100)    NOT NULL);";

    const char *subject = "CREATE TABLE subject("
                          "id        INTEGER PRIMARY KEY   AUTOINCREMENT NOT NULL,"
                          "name      CHAR(100) NOT NULL,"
                          "min_pass  INT       NOT NULL,"
                          "max_mark  INT       NOT NULL);";

    const char *marks = "CREATE TABLE marks("
                        "id         INTEGER PRIMARY KEY  AUTOINCREMENT NOT NULL,"
                        "student_id INT  NOT NULL,"
                        "subject_id INT  NOT NULL,"
                        "mark       INT  NOT NULL);";

    const char *subjectinsert = "INSERT INTO subject (name, min_pass, max_mark) VALUES "
                                "('REG_LANG',35,100),"
                                "('ENGLISH',35,100),"
                                "('MATHS',35,100),"
                                "('SCIENCE',35,100),"
                                "('SOCIAL' ,35,100);";

    cout << "This will overwrite existing tables and data if any. Continue Y/N?";
    char ans = 'N';
    cin >> ans;

    if (!(ans == 'Y' || ans == 'y'))
        return;
    /* Dropping exising tables */
    runsql(db, "DROP TABLE IF EXISTS marks;");
    runsql(db, "DROP TABLE IF EXISTS student;");
    runsql(db, "DROP TABLE IF EXISTS subject;");

    /* creating new tables */
    runsql(db, student);
    runsql(db, subject);
    runsql(db, marks);
    runsql(db, subjectinsert);
    cout << "Successfully generated tables and subjects inserted. Ready to go!" << endl;
    return;
}

void showstudent(sqlite3 *db)
{
    const char *sql = "SELECT * FROM student;";
    runsql(db, sql);
    return;
}

void showstudentmarks(sqlite3 *db)
{
    const char *sql = "SELECT s.name as name, sj.name as subject_name, m.mark  as mark FROM marks m "
                      "LEFT JOIN student s ON s.id = m.student_id "
                      "LEFT JOIN subject sj ON sj.id = m.subject_id;";
    runsql(db, sql);
    return;
}

namespace
{
    using Statement = unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

    Statement prepare(sqlite3 *db, const char *sql)
    {
        sqlite3_stmt *stmt = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            cerr << sqlite3_errmsg(db) << endl;
        return Statement(stmt, sqlite3_finalize);
    }
}

void addstudent(sqlite3 *db)
{
    string name, roll;
    cout << "Enter Name > ";
    if (!getline(cin >> ws, name)) return;
    cout << "Enter Roll Number > ";
    if (!getline(cin, roll) || roll.empty()) return;

    auto stmt = prepare(db, "INSERT INTO student (name, roll_no) VALUES (?, ?)");
    if (!stmt) return;
    if (sqlite3_bind_text(stmt.get(), 1, name.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK ||
        sqlite3_bind_text(stmt.get(), 2, roll.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK ||
        sqlite3_step(stmt.get()) != SQLITE_DONE)
        cerr << sqlite3_errmsg(db) << endl;
}

void addmarks(sqlite3 *db)
{
    string roll, line;
    const array<const char *, 5> subjects = {"REG_LANG", "ENGLISH", "MATHS", "SCIENCE", "SOCIAL"};
    array<int, 5> scores{};
    cout << "Enter Roll Number > ";
    if (!getline(cin >> ws, roll)) return;
    for (size_t i = 0; i < subjects.size(); ++i)
    {
        cout << "Enter Marks for " << subjects[i] << "> ";
        if (!getline(cin, line)) return;
        istringstream input(line);
        char extra;
        if (!(input >> scores[i]) || (input >> extra) || scores[i] < 0 || scores[i] > 100)
        {
            cerr << "Expected a whole number from 0 to 100. No marks saved." << endl;
            return;
        }
    }

    auto stmt = prepare(db, "INSERT INTO marks (student_id, subject_id, mark) "
                            "SELECT student.id, subject.id, ? FROM student CROSS JOIN subject "
                            "WHERE student.roll_no = ? AND subject.name = ?");
    if (!stmt) return;
    if (sqlite3_exec(db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
    {
        cerr << sqlite3_errmsg(db) << endl;
        return;
    }
    for (size_t i = 0; i < subjects.size(); ++i)
    {
        sqlite3_reset(stmt.get());
        if (sqlite3_bind_int(stmt.get(), 1, scores[i]) != SQLITE_OK ||
            sqlite3_bind_text(stmt.get(), 2, roll.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK ||
            sqlite3_bind_text(stmt.get(), 3, subjects[i], -1, SQLITE_STATIC) != SQLITE_OK ||
            sqlite3_step(stmt.get()) != SQLITE_DONE || sqlite3_changes(db) != 1)
        {
            cerr << "Could not save marks. Check the roll number and subjects." << endl;
            sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
            return;
        }
    }
    if (sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK)
    {
        cerr << sqlite3_errmsg(db) << endl;
        sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
    }
}

void runchoice(int choice, sqlite3 *db)
{
    switch (choice)
    {
    case 1:
        createtables(db);
        break;
    case 2:
        showstudent(db);
        break;
    case 3:
        showstudentmarks(db);
        break;
    case 4:
        addstudent(db);
        break;
    case 5:
        addmarks(db);
        break;
    default:
        break;
    }
}

void displaymenu(sqlite3 *db)
{
    int choice;
    const char *menu =
        "MENU:\n"
        "=====\n"
        "1)Initialize Database - First Time only. \033[1;31m(Warning This will overwrite your previous data)\033[0m\n"
        "2)Show Student\n"
        "3)Show Student Marks\n"
        "4)Add Student\n"
        "5)Add Student Mark\n"
        "6)Quit\n";
    while (1)
    {
        cout << menu << endl
             << "Your Choice > ";
        if (!(cin >> choice))
        {
            if (cin.eof())
                break; // end of input (Ctrl-D or piped input): exit instead of looping forever
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Please enter a number from 1 to 6\n"
                 << endl;
            continue;
        }
        if (choice > 6 || choice < 1)
        {
            cout << "Wrong Choice\n"
                 << endl;
            continue;
        }
        if (choice == 6)
            break;
        runchoice(choice, db);
    }
}
