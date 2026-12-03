/*
 * ============================================================================
 * PROLOGUE
 * ----------------------------------------------------------------------------
 * Program Name : EECS 348 Assignment 7 - Object-Oriented MySQL Database Program
 *                (command-line client version)
 * Description  : Creates the five tables (Student7, Faculty7, Course7,
 *                Offering7, Enrollment7) in the user's EECS MySQL database,
 *                then runs the 12 required SQL queries and prints each with
 *                its number, description and a table of results.
 *                NOTE: This version sends SQL through the "mysql" command-line
 *                client instead of the MySQL Connector/C++ library, because
 *                the Connector/C++ headers (mysql_driver.h) and library are
 *                not installed on the machine used (engr1005-07).
 * Inputs       : Entered at run time: KU logon id and MySQL password (from
 *                Canvas, Lab 12 comment). Table data is built into the program
 *                from Assignment7SQLTables.zip.
 * Output       : For each of the 12 queries: number, description, result table.
 * Collaborators: None.
 * Other Sources: Claude (Anthropic) was used to draft this code and its
 *                comments; I reviewed and modified it.
 * Author       : Nathaniel Lanter
 * Creation Date: December 1, 2026
 * Revision Date: December 3, 2026
 * Compile      : g++ Assignment7.cpp -o Assignment7.exe
 * ============================================================================
 */

// ---- Standard library headers (author: Nathaniel Lanter / Claude draft) ----
#include <iostream>                 // cout / cin / cerr for console I/O
#include <string>                   // std::string for SQL text
#include <vector>                   // std::vector for table and query lists
#include <cstdio>                   // popen / pclose / fputs / fflush
#include <cstdlib>                  // setenv (passes the password to mysql)
#include <cctype>                   // isalnum for validating the logon id
#include <termios.h>                // turns off terminal echo for the password
#include <unistd.h>                 // STDIN_FILENO used with termios

using namespace std;                // avoids typing std:: everywhere

// ============================================================================
// Class: MySqlClient
// Purpose: sends SQL text to the "mysql" command-line program and lets it
//          print results as a table straight to the screen.
// Block author: Nathaniel Lanter / Claude draft
// ============================================================================
class MySqlClient {
private:
    string command;                  // full shell command used to start mysql

public:
    // Builds the command. The password goes in the MYSQL_PWD environment
    // variable so it never appears on the command line.
    MySqlClient(const string& host, const string& user,
                const string& pass, const string& schema) {
        setenv("MYSQL_PWD", pass.c_str(), 1);                 // hand password to mysql safely
        command = "mysql -h " + host + " -u " + user +        // server and username
                  " --table -D " + schema + " 2>&1";          // table-style output, our database
    }

    // Runs one batch of SQL in a single mysql session. Returns true on success.
    bool run(const string& sqlText) {
        fflush(stdout);                                       // flush our text before mysql prints
        FILE* pipe = popen(command.c_str(), "w");             // start mysql, we write to its input
        if (!pipe) return false;                              // could not start mysql
        fputs(sqlText.c_str(), pipe);                         // send the SQL
        int status = pclose(pipe);                            // wait for mysql to finish
        return status == 0;                                   // 0 means no SQL or login error
    }
};

// ============================================================================
// Class: SchemaManager
// Purpose: builds the SQL that creates and fills the five "7" tables.
// Block author: Nathaniel Lanter / Claude draft (data copied from the zip)
// ============================================================================
class SchemaManager {
private:
    // One table = its name, CREATE statement and rows of values.
    struct TableDef {
        string name;                 // table name, e.g. "Student7"
        string createSql;            // CREATE TABLE text
        vector<string> rows;         // each entry is the inside of VALUES(...)
    };

    MySqlClient& db;                 // shared client (not owned here)
    vector<TableDef> tables;         // all five table definitions

    // Fills the 'tables' vector. Rows follow the column order in createSql.
    void defineTables() {
        tables = {
            { "Course7",
              "CREATE TABLE Course7 (CourseNo CHAR(6), CrsDesc VARCHAR(50), "
              "CrsUnits INTEGER, PRIMARY KEY (CourseNo))",
              {
            "'FIN300', 'FUNDAMENTALS OF FINANCE', 4",
            "'FIN450', 'PRINCIPLES OF INVESTMENTS', 4",
            "'FIN480', 'CORPORATE FINANCE', 4",
            "'IS320', 'FUNDAMENTALS OF BUSINESS PROGRAMMING', 4",
            "'IS460', 'SYSTEMS ANALYSIS', 4",
            "'IS470', 'BUSINESS DATA COMMUNICATIONS', 4",
            "'IS480', 'FUNDAMENTALS OF DATABASE MANAGEMENT', 4"
              } },
            { "Student7",
              "CREATE TABLE Student7 (StdNo CHAR(11), StdFirstName VARCHAR(50), "
              "StdLastName VARCHAR(50), StdCity VARCHAR(50), StdState CHAR(2), "
              "StdZip CHAR(10), StdMajor CHAR(6), StdClass CHAR(6), "
              "StdGPA DECIMAL(3,2) DEFAULT 0, PRIMARY KEY (StdNo))",
              {
            "'123-45-6789', 'HOMER', 'WELLS', 'SEATTLE', 'WA', '98121-1111', 'IS', 'FR', 3.00",
            "'124-56-7890', 'BOB', 'NORBERT', 'BOTHELL', 'WA', '98011-2121', 'FIN', 'JR', 2.70",
            "'234-56-7890', 'CANDY', 'KENDALL', 'TACOMA', 'WA', '99042-3321', 'ACCT', 'JR', 3.50",
            "'345-67-8901', 'WALLY', 'KENDALL', 'SEATTLE', 'WA', '98123-1141', 'IS', 'SR', 2.80",
            "'456-78-9012', 'JOE', 'ESTRADA', 'SEATTLE', 'WA', '98121-2333', 'FIN', 'SR', 3.20",
            "'567-89-0123', 'MARIAH', 'DODGE', 'SEATTLE', 'WA', '98114-0021', 'IS', 'JR', 3.60",
            "'678-90-1234', 'TESS', 'DODGE', 'REDMOND', 'WA', '98116-2344', 'ACCT', 'SO', 3.30",
            "'789-01-2345', 'ROBERTO', 'MORALES', 'SEATTLE', 'WA', '98121-2212', 'FIN', 'JR', 2.50",
            "'876-54-3210', 'CRISTOPHER', 'COLAN', 'SEATTLE', 'WA', '98114-1332', 'IS', 'SR', 4.00",
            "'890-12-3456', 'LUKE', 'BRAZZI', 'SEATTLE', 'WA', '98116-0021', 'IS', 'SR', 2.20",
            "'901-23-4567', 'WILLIAM', 'PILGRIM', 'BOTHELL', 'WA', '98113-1885', 'IS', 'SO', 3.80"
              } },
            { "Faculty7",
              "CREATE TABLE Faculty7 (FacNo CHAR(11), FacFirstName VARCHAR(30), "
              "FacLastName VARCHAR(30), FacCity VARCHAR(30), FacState CHAR(2), "
              "FacDept CHAR(10), FacRank CHAR(4), FacSalary DECIMAL(10,2), "
              "FacSupervisor CHAR(11), FacHireDate DATE, FacZipCode CHAR(10), "
              "PRIMARY KEY (FacNo))",
              {
            "'543-21-0987', 'VICTORIA', 'EMMANUEL', 'BOTHELL', 'WA', 'MS', 'PROF', 120000.0, NULL, '2008-04-15', '98011-2242'",
            "'765-43-2109', 'NICKI', 'MACON', 'BELLEVUE', 'WA', 'FIN', 'PROF', 65000.00, NULL, '2009-04-11', '98015-9945'",
            "'654-32-1098', 'LEONARD', 'FIBON', 'SEATTLE', 'WA', 'MS', 'ASSC', 70000.00, '543-21-0987', '2006-05-01', '98121-0094'",
            "'098-76-5432', 'LEONARD', 'VINCE', 'SEATTLE', 'WA', 'MS', 'ASST', 35000.00, '654-32-1098', '2007-04-10', '98111-9921'",
            "'876-54-3210', 'CRISTOPHER', 'COLAN', 'SEATTLE', 'WA', 'MS', 'ASST', 40000.00, '654-32-1098', '2011-03-01', '98114-1332'",
            "'987-65-4321', 'JULIA', 'MILLS', 'SEATTLE', 'WA', 'FIN', 'ASSC', 75000.00, '765-43-2109', '2012-03-15', '98114-9954'"
              } },
            { "Offering7",
              "CREATE TABLE Offering7 (OfferNo INTEGER, CourseNo CHAR(6), "
              "OffTerm CHAR(6), OffYear INTEGER, OffLocation VARCHAR(30), "
              "OffTime VARCHAR(10), FacNo CHAR(11), OffDays CHAR(6) DEFAULT 'MW', "
              "PRIMARY KEY (OfferNo))",
              {
            "1111, 'IS320', 'SUMMER', 2020, 'BLM302', '10:30:00', NULL, 'MW'",
            "1234, 'IS320', 'FALL', 2019, 'BLM302', '10:30:00', '098-76-5432', 'MW'",
            "2222, 'IS460', 'SUMMER', 2019, 'BLM412', '13:30:00', NULL, 'TTH'",
            "3333, 'IS320', 'SPRING', 2020, 'BLM214', '08:30:00', '098-76-5432', 'MW'",
            "4321, 'IS320', 'FALL', 2019, 'BLM214', '15:30:00', '098-76-5432', 'TTH'",
            "4444, 'IS320', 'WINTER', 2020, 'BLM302', '15:30:00', '543-21-0987', 'TTH'",
            "5555, 'FIN300', 'WINTER', 2020, 'BLM207', '08:30:00', '765-43-2109', 'MW'",
            "5678, 'IS480', 'WINTER', 2020, 'BLM302', '10:30:00', '987-65-4321', 'MW'",
            "5679, 'IS480', 'SPRING', 2020, 'BLM412', '15:30:00', '876-54-3210', 'TTH'",
            "6666, 'FIN450', 'WINTER', 2020, 'BLM212', '10:30:00', '987-65-4321', 'TTH'",
            "7777, 'FIN480', 'SPRING', 2020, 'BLM305', '13:30:00', '765-43-2109', 'MW'",
            "8888, 'IS320', 'SUMMER', 2020, 'BLM405', '13:30:00', '654-32-1098', 'MW'",
            "9876, 'IS460', 'SPRING', 2020, 'BLM307', '13:30:00', '654-32-1098', 'TTH'"
              } },
            { "Enrollment7",
              "CREATE TABLE Enrollment7 (OfferNo INTEGER, StdNo CHAR(11), "
              "EnrGrade DECIMAL(3,2), PRIMARY KEY (OfferNo, StdNo))",
              {
            "1234, '123-45-6789', 3.30",
            "1234, '234-56-7890', 3.50",
            "1234, '345-67-8901', 3.20",
            "1234, '456-78-9012', 3.10",
            "1234, '567-89-0123', 3.80",
            "1234, '678-90-1234', 3.40",
            "4321, '123-45-6789', 3.50",
            "4321, '124-56-7890', 3.20",
            "4321, '789-01-2345', 3.50",
            "4321, '876-54-3210', 3.10",
            "4321, '890-12-3456', 3.40",
            "4321, '901-23-4567', 3.10",
            "5555, '123-45-6789', 3.20",
            "5555, '124-56-7890', 2.70",
            "5678, '123-45-6789', 3.20",
            "5678, '234-56-7890', 2.80",
            "5678, '345-67-8901', 3.30",
            "5678, '456-78-9012', 3.40",
            "5678, '567-89-0123', 2.60",
            "5679, '123-45-6789', 2.00",
            "5679, '124-56-7890', 3.70",
            "5679, '678-90-1234', 3.30",
            "5679, '789-01-2345', 3.80",
            "5679, '890-12-3456', 2.90",
            "5679, '901-23-4567', 3.10",
            "6666, '234-56-7890', 3.10",
            "6666, '567-89-0123', 3.60",
            "7777, '876-54-3210', 3.40",
            "7777, '890-12-3456', 3.70",
            "7777, '901-23-4567', 3.40",
            "9876, '124-56-7890', 3.50",
            "9876, '234-56-7890', 3.20",
            "9876, '345-67-8901', 3.20",
            "9876, '456-78-9012', 3.40",
            "9876, '567-89-0123', 2.60",
            "9876, '678-90-1234', 3.30",
            "9876, '901-23-4567', 4.00",
            "1111, '901-23-4567', 0.00"
              } }
        };
    }

public:
    // Stores the client and builds the table definitions.
    explicit SchemaManager(MySqlClient& client) : db(client) {
        defineTables();              // load the definitions into memory
    }

    // Drops old copies, recreates each table and inserts its rows. Everything
    // is sent in ONE mysql session (fewer connections than one per statement).
    // Dropping first lets the program be re-run from a clean state.
    bool createAll() {
        string sql;                                           // all setup SQL in one string
        for (const TableDef& t : tables) {                    // each table
            sql += "DROP TABLE IF EXISTS " + t.name + ";\n";  // remove old version
            sql += t.createSql + ";\n";                       // build the table
            for (const string& r : t.rows)                    // each data row
                sql += "INSERT INTO " + t.name + " VALUES (" + r + ");\n"; // add the row
        }
        return db.run(sql);                                   // send it all at once
    }
};

// ============================================================================
// Class: QueryRunner
// Purpose: holds the 12 assignment queries and runs/prints them in order.
// Block author: Nathaniel Lanter / Claude draft
// ============================================================================
class QueryRunner {
private:
    // One assignment query. 'modifySql' is used by queries 10 and 12, which
    // change data first; 'selectSql' is always what gets displayed.
    struct QueryItem {
        int number;                  // query number 1-12
        string description;          // wording from the assignment
        string modifySql;            // INSERT/UPDATE to run first ("" if none)
        string selectSql;            // SELECT whose result is printed
    };

    MySqlClient& db;                 // shared client
    vector<QueryItem> queries;       // the 12 queries

    // Fills the query list using the "7" table names.
    void defineQueries() {
        queries = {
            { 1, "Retrieve all students majoring in 'IS'.", "",
              "SELECT * FROM Student7 WHERE StdMajor = 'IS'" },

            { 2, "Find the student numbers of students who have enrolled in more than two courses.", "",
              "SELECT StdNo FROM Enrollment7 GROUP BY StdNo HAVING COUNT(*) > 2" },

            // 2025 - 15 years = 2010, so hired in 2010 or earlier qualifies.
            { 3, "List the first and last names of professors employed more than 15 years as of 2025 (hired in 2010 or earlier).", "",
              "SELECT FacFirstName, FacLastName FROM Faculty7 WHERE YEAR(FacHireDate) <= 2010" },

            { 4, "Retrieve all course numbers offered in Summer 2020.", "",
              "SELECT CourseNo FROM Offering7 WHERE OffTerm = 'SUMMER' AND OffYear = 2020" },

            // LIKE '98114%' matches zips such as 98114-1332 (column holds ZIP+4).
            { 5, "List the first and last names of professors who live in Zip code 98114.", "",
              "SELECT FacFirstName, FacLastName FROM Faculty7 WHERE FacZipCode LIKE '98114%'" },

            { 6, "Retrieve the second-highest GPA from the Student table.", "",
              "SELECT MAX(StdGPA) AS SecondHighestGPA FROM Student7 "
              "WHERE StdGPA < (SELECT MAX(StdGPA) FROM Student7)" },

            { 7, "Retrieve the first and last names of individuals who appear in both the Student and Faculty tables.", "",
              "SELECT DISTINCT s.StdFirstName, s.StdLastName FROM Student7 s "
              "JOIN Faculty7 f ON s.StdFirstName = f.FacFirstName AND s.StdLastName = f.FacLastName" },

            { 8, "Retrieve each student's number, first and last name, and the number of courses selected.", "",
              "SELECT s.StdNo, s.StdFirstName, s.StdLastName, COUNT(e.OfferNo) AS NumCourses "
              "FROM Student7 s LEFT JOIN Enrollment7 e ON s.StdNo = e.StdNo "
              "GROUP BY s.StdNo, s.StdFirstName, s.StdLastName" },

            { 9, "Retrieve the names and salaries of the top three highest-paid professors.", "",
              "SELECT FacFirstName, FacLastName, FacSalary FROM Faculty7 "
              "ORDER BY FacSalary DESC LIMIT 3" },

            { 10, "Insert junior CS student ALICE SMITH from TOPEKA, KS 66610-1234 (888-88-8888, GPA 3.85), then display the Student table.",
              "INSERT INTO Student7 (StdNo, StdFirstName, StdLastName, StdCity, StdState, StdZip, StdMajor, StdClass, StdGPA) "
              "VALUES ('888-88-8888', 'ALICE', 'SMITH', 'TOPEKA', 'KS', '66610-1234', 'CS', 'JR', 3.85)",
              "SELECT * FROM Student7" },

            { 11, "Retrieve all student information for students with no enrollment records.", "",
              "SELECT * FROM Student7 s WHERE NOT EXISTS "
              "(SELECT 1 FROM Enrollment7 e WHERE e.StdNo = s.StdNo)" },

            // The assignment gives no zip for Overland Park; 66210 is a valid one.
            { 12, "BOB NORBERT moved to Overland Park, KS. Update his city/state/zip, then display the Student table.",
              "UPDATE Student7 SET StdCity = 'OVERLAND PARK', StdState = 'KS', StdZip = '66210' "
              "WHERE StdFirstName = 'BOB' AND StdLastName = 'NORBERT'",
              "SELECT * FROM Student7" }
        };
    }

public:
    // Stores the client and builds the query list.
    explicit QueryRunner(MySqlClient& client) : db(client) {
        defineQueries();             // load the 12 queries
    }

    // Runs every query in order. Stops and reports if any query fails.
    bool runAll() {
        for (const QueryItem& q : queries) {                          // each query in turn
            cout << q.number << ". " << q.description << "\n";        // number + description
            string sql;                                               // SQL for this query
            if (!q.modifySql.empty()) sql += q.modifySql + ";\n";     // INSERT/UPDATE first if present
            sql += q.selectSql + ";\n";                               // then the SELECT to display
            if (!db.run(sql)) return false;                           // run it; mysql prints the table
            cout << "\n";                                             // blank line between queries
        }
        return true;                                                  // all 12 succeeded
    }
};

// ============================================================================
// Class: Credentials
// Purpose: asks the user for logon id and password (password is hidden).
// Block author: Nathaniel Lanter / Claude draft
// ============================================================================
class Credentials {
public:
    string user;                     // full MySQL username, e.g. 348f26_l367r860
    string password;                 // MySQL password from Canvas

    // Prompts for both values; the program never stores them in the source.
    bool prompt() {
        string logon;                                         // KU logon id only
        cout << "KU logon id (e.g. l367r860): ";              // ask for the id
        getline(cin, logon);                                  // read it
        for (char c : logon)                                  // the id goes into a shell command,
            if (!isalnum((unsigned char)c) && c != '_') {     // so allow only letters, digits, _
                cerr << "Invalid logon id.\n";                // reject anything else
                return false;                                 // stop
            }
        user = "348f26_" + logon;                             // add the required prefix
        cout << "MySQL password: ";                           // ask for the password
        termios oldt{};                                       // saved terminal settings
        tcgetattr(STDIN_FILENO, &oldt);                       // read current settings
        termios newt = oldt;                                  // copy to modify
        newt.c_lflag &= ~ECHO;                                // turn off echo so password is hidden
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);              // apply hidden mode
        getline(cin, password);                               // read the password
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);              // restore normal echo
        cout << "\n\n";                                       // move to a fresh line
        return true;                                          // credentials collected
    }
};

// ============================================================================
// main: ties the classes together.
// Block author: Nathaniel Lanter / Claude draft
// ============================================================================
int main() {
    Credentials creds;                                        // object that collects login info
    if (!creds.prompt()) return 1;                            // ask the user; quit on bad input

    // Database name equals the username (e.g. 348f26_l367r860).
    MySqlClient db("mysql.eecs.ku.edu", creds.user, creds.password, creds.user); // set up client

    SchemaManager schema(db);                                 // object that builds tables
    if (!schema.createAll()) {                                // create + fill the five tables
        cerr << "Table setup failed (check logon id and password).\n"; // login or SQL error
        return 1;                                             // failure
    }

    QueryRunner runner(db);                                   // object that runs queries
    if (!runner.runAll()) {                                   // run all 12 and print results
        cerr << "A query failed.\n";                          // mysql already printed the reason
        return 1;                                             // failure
    }
    return 0;                                                 // success
}
