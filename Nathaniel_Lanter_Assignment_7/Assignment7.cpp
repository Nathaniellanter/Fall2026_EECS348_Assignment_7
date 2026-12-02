/*
 * ============================================================================
 * PROLOGUE
 * ----------------------------------------------------------------------------
 * Program Name : EECS 348 Assignment 7 - Object-Oriented MySQL Database Program
 * Description  : Connects to the EECS MySQL server, creates five tables
 *                (Student7, Faculty7, Course7, Enrollment7, Offering7), loads
 *                their data, then runs 12 SQL queries and prints each result
 *                in table format with the query number and description.
 * Inputs       : Entered at run time: KU logon id and MySQL password (from
 *                Canvas, Lab 12 comment). Table data is built into the program
 *                from the files in Assignment7SQLTables.zip.
 * Output       : For each of the 12 queries: the query number, its
 *                description, and its results shown as a text table.
 * Collaborators: None.
 * Other Sources: Claude (Anthropic) was used to draft this code and its
 *                comments; I reviewed and modified it. Claude's draft was one
 *                of the two GenAI programs analyzed in Assignment7GenAI.pdf.
 *                MySQL Connector/C++ docs: https://dev.mysql.com/doc/connector-cpp/
 * Author       : Nathaniel Lanter
 * Creation Date: December 1, 2026
 * Revision Date: December 1, 2026
 * Compile      : g++ Assignment7.cpp -o Assignment7 -lmysqlcppconn
 * ============================================================================
 */

// ---- Standard library headers (author: Nathaniel Lanter / Claude draft) ----
#include <iostream>                 // cout / cin / cerr for console I/O
#include <iomanip>                  // setw / left for aligning table columns
#include <memory>                   // unique_ptr so objects free themselves
#include <string>                   // std::string for SQL text and cell values
#include <vector>                   // std::vector to hold rows and query lists
#include <algorithm>                // std::max for computing column widths
#include <termios.h>                // lets us turn off terminal echo (password)
#include <unistd.h>                 // STDIN_FILENO constant used with termios

// ---- MySQL Connector/C++ headers required by the assignment ----
#include <mysql_driver.h>           // MySQL driver object (opens connections)
#include <mysql_connection.h>       // the Connection class
#include <cppconn/statement.h>      // Statement: runs SQL text
#include <cppconn/resultset.h>      // ResultSet: rows returned by a SELECT
#include <cppconn/resultset_metadata.h> // column names/count for printing
#include <cppconn/exception.h>      // SQLException for error handling

using namespace std;                // avoids typing std:: everywhere

// ============================================================================
// Class: DatabaseConnection
// Purpose: owns the single MySQL connection (RAII: closes when destroyed).
// Block author: Nathaniel Lanter / Claude draft
// ============================================================================
class DatabaseConnection {
private:
    unique_ptr<sql::Connection> conn;   // the live connection; auto-deleted

public:
    // Opens a connection to the server and selects the user's schema.
    DatabaseConnection(const string& host, const string& user,
                       const string& pass, const string& schema) {
        sql::mysql::MySQL_Driver* driver =
            sql::mysql::get_mysql_driver_instance();  // driver is a singleton; do NOT delete it
        conn.reset(driver->connect(host, user, pass)); // log in to the server
        conn->setSchema(schema);                       // choose which database to use
    }

    // Runs a statement that returns no rows (CREATE, DROP, INSERT, UPDATE).
    void execute(const string& sqlText) {
        unique_ptr<sql::Statement> stmt(conn->createStatement()); // make a statement
        stmt->execute(sqlText);                                   // send the SQL to MySQL
    }

    // Gives other classes a raw pointer so they can create statements too.
    sql::Connection* get() { return conn.get(); }
};

// ============================================================================
// Class: SchemaManager
// Purpose: creates the five "7" tables and fills them with the given data.
// Block author: Nathaniel Lanter / Claude draft (data copied from the zip)
// ============================================================================
class SchemaManager {
private:
    // One table = its name, its CREATE statement, and its rows of values.
    struct TableDef {
        string name;                 // table name, e.g. "Student7"
        string createSql;            // CREATE TABLE text
        vector<string> rows;         // each entry is the inside of VALUES(...)
    };

    DatabaseConnection& db;          // shared connection (not owned here)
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
    // Stores the connection and builds the table definitions.
    explicit SchemaManager(DatabaseConnection& connection) : db(connection) {
        defineTables();              // load the definitions into memory
    }

    // Drops any old copy of each table, recreates it, and inserts its rows.
    // Dropping first means the program can be re-run and always starts clean
    // (queries 10 and 12 change data, so a clean start matters).
    void createAll() {
        for (const TableDef& t : tables) {                    // visit each table
            db.execute("DROP TABLE IF EXISTS " + t.name);     // remove old version
            db.execute(t.createSql);                          // build the table
            for (const string& r : t.rows) {                  // visit each data row
                db.execute("INSERT INTO " + t.name +
                           " VALUES (" + r + ")");            // add one row
            }
        }
    }
};

// ============================================================================
// Class: TablePrinter
// Purpose: prints a ResultSet as an aligned text table.
// Block author: Nathaniel Lanter / Claude draft
// ============================================================================
class TablePrinter {
public:
    static void print(sql::ResultSet* rs) {
        sql::ResultSetMetaData* meta = rs->getMetaData();   // column info (owned by rs)
        unsigned int cols = meta->getColumnCount();         // how many columns

        vector<string> headers;                             // column titles
        vector<size_t> widths;                              // widest text per column
        for (unsigned int c = 1; c <= cols; ++c) {          // JDBC-style: columns start at 1
            headers.push_back(meta->getColumnLabel(c));     // use alias if one exists
            widths.push_back(headers.back().size());        // header sets minimum width
        }

        vector<vector<string>> data;                        // every row as strings
        while (rs->next()) {                                // move to next row
            vector<string> row;                             // one row being built
            for (unsigned int c = 1; c <= cols; ++c) {      // each column in the row
                string cell = rs->isNull(c) ? "NULL" : string(rs->getString(c)); // text of cell
                widths[c - 1] = max(widths[c - 1], cell.size()); // widen column if needed
                row.push_back(cell);                        // keep the cell
            }
            data.push_back(row);                            // keep the row
        }

        printSeparator(widths);                             // top border
        printRow(headers, widths);                          // header line
        printSeparator(widths);                             // line under header
        for (const auto& row : data) printRow(row, widths); // all data rows
        printSeparator(widths);                             // bottom border
        cout << "(" << data.size() << " row" << (data.size() == 1 ? "" : "s") << ")\n\n"; // row count
    }

private:
    // Draws a line like +-----+------+ matching the column widths.
    static void printSeparator(const vector<size_t>& w) {
        cout << "+";                                        // left edge
        for (size_t x : w) cout << string(x + 2, '-') << "+"; // dashes for each column
        cout << "\n";                                       // end of line
    }

    // Prints one row of cells left-aligned in their columns.
    static void printRow(const vector<string>& cells, const vector<size_t>& w) {
        cout << "|";                                        // left edge
        for (size_t i = 0; i < cells.size(); ++i)           // each cell
            cout << " " << left << setw((int)w[i]) << cells[i] << " |"; // padded cell
        cout << "\n";                                       // end of line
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

    DatabaseConnection& db;          // shared connection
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
    // Stores the connection and builds the query list.
    explicit QueryRunner(DatabaseConnection& connection) : db(connection) {
        defineQueries();             // load the 12 queries
    }

    // Runs every query in order and prints number, description, and results.
    void runAll() {
        for (const QueryItem& q : queries) {                          // each query in turn
            cout << q.number << ". " << q.description << "\n";        // number + description
            if (!q.modifySql.empty()) db.execute(q.modifySql);        // run INSERT/UPDATE first if present
            unique_ptr<sql::Statement> stmt(db.get()->createStatement());           // statement lives as long as the result
            unique_ptr<sql::ResultSet> rs(stmt->executeQuery(q.selectSql));         // run the SELECT
            TablePrinter::print(rs.get());                            // show results as a table
        }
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
    void prompt() {
        string logon;                                         // KU logon id only
        cout << "KU logon id (e.g. l367r860): ";              // ask for the id
        getline(cin, logon);                                  // read it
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
    }
};

// ============================================================================
// main: ties the classes together.
// Block author: Nathaniel Lanter / Claude draft
// ============================================================================
int main() {
    try {
        Credentials creds;                                    // object that collects login info
        creds.prompt();                                       // ask the user

        // Database name equals the username (e.g. 348f26_l367r860).
        DatabaseConnection db("tcp://mysql.eecs.ku.edu:3306",
                              creds.user, creds.password, creds.user); // connect

        SchemaManager schema(db);                             // object that builds tables
        schema.createAll();                                   // create + fill the five tables

        QueryRunner runner(db);                               // object that runs queries
        runner.runAll();                                      // run all 12 and print results
    } catch (sql::SQLException& e) {                          // any MySQL error lands here
        cerr << "MySQL error: " << e.what()                   // human-readable message
             << " (code " << e.getErrorCode() << ")\n";       // MySQL error number
        return 1;                                             // non-zero = failure
    }
    return 0;                                                 // success
}
