# CDB - File-Based Mini Database System

CDB is a small database management system written in the C programming language. It runs in the terminal and stores its data in files.

This project was created to practice basic and advanced C topics in one complete application. It does not use an external database library.

## Features

- Create, open, list, and delete databases
- Create, list, update, and delete tables
- Add columns with different data types
- Add, show, update, search, sort, and delete records
- Give every record an automatic and unique ID
- Validate integer, float, character, string, and boolean values
- Store records in a doubly linked list
- Restore the last deleted record with an undo stack
- Store operations in a FIFO queue
- Search records quickly with a hash table
- Create a Binary Search Tree index for a selected column
- Sort records with Bubble Sort or Merge Sort
- Save and load databases with text and binary files
- Create and restore backups
- Write program events to a log file
- Use Admin, Editor, and Viewer roles
- Use menu mode or command mode
- Run automatic module tests
- Build debug and release versions with Make

## Supported Data Types

| Type | Example |
| --- | --- |
| `INTEGER` | `25` |
| `FLOAT` | `42500.50` |
| `CHARACTER` | `A` |
| `STRING` | `Ahmet Yilmaz` |
| `BOOLEAN` | `true` or `false` |

## Data Structures Used

| Data structure | Use in CDB |
| --- | --- |
| Struct | Stores databases, tables, columns, records, and fields |
| Union | Stores different field value types in the same structure |
| Enum | Defines data types, errors, roles, permissions, and operations |
| Dynamic array | Stores a changing number of tables and columns |
| Doubly linked list | Stores records and supports forward and backward movement |
| Stack | Stores deleted records for the undo operation |
| Queue | Stores add, update, and delete operations in FIFO order |
| Hash table | Finds a record quickly by ID and handles collisions with chaining |
| Binary Search Tree | Indexes a selected numeric column and supports ordered searches |

## Project Architecture

```text
CDB/
├── src/
│   ├── main.c
│   ├── database.c
│   ├── table.c
│   ├── record.c
│   ├── query.c
│   ├── file_manager.c
│   ├── index.c
│   ├── logger.c
│   ├── backup.c
│   └── utils.c
├── include/
│   ├── database.h
│   ├── table.h
│   ├── record.h
│   ├── query.h
│   ├── file_manager.h
│   ├── index.h
│   ├── logger.h
│   ├── backup.h
│   └── utils.h
├── tests/
│   ├── test_main.c
│   ├── test_helpers.c
│   ├── test_helpers.h
│   ├── test_database.c
│   ├── test_table.c
│   ├── test_record.c
│   ├── test_query.c
│   ├── test_file_manager.c
│   ├── test_index.c
│   └── test_utils.c
├── data/
├── backups/
├── logs/
├── screenshots/
├── makefile
└── README.md
```

### Module Responsibilities

| Module | Responsibility |
| --- | --- |
| `main.c` | Main menu, database menu, roles, permissions, and command mode |
| `database.c` | Database creation and database information |
| `table.c` | Table and column operations |
| `record.c` | Record operations, linked list, validation, and undo stack |
| `query.c` | Search, filter, Bubble Sort, and Merge Sort |
| `file_manager.c` | Text and binary save/load operations |
| `index.c` | Hash table and Binary Search Tree indexes |
| `logger.c` | FIFO operation queue and log messages |
| `backup.c` | Backup creation, listing, and restoration |
| `utils.c` | Input conversion, errors, roles, and permissions |

## Installation

### Requirements

- A C11 compiler such as GCC or Clang
- Make
- A terminal

### Clone the Project

```bash
git clone https://github.com/YOUR_USERNAME/CDB.git
cd CDB
```

Replace `YOUR_USERNAME` with your GitHub username.

## Build

Build the normal version:

```bash
make
```

Build and run the program:

```bash
make run
```

Build the debug version:

```bash
make debug
./cdb
```

Build the release version:

```bash
make release
```

Remove generated executable files:

```bash
make clean
```

`make clean` only removes the `cdb` and `cdb_tests` executable files. It does not delete saved databases, logs, or backups.

## Usage Examples

Start the program:

```bash
./cdb
```

First, select a role:

```text
Select role:
1. Admin
2. Editor
3. Viewer
Enter your choice: 1
```

### Create a Database

```text
Enter your choice: 1
Enter database name: company
Database created: company
```

### Create a Table

Example table:

```text
Table name: employees
Column count: 4

1. id - INTEGER
2. name - STRING
3. salary - FLOAT
4. active - BOOLEAN
```

### Add a Record

```text
Enter table name: employees
Enter name: Ahmet Yilmaz
Enter salary: 42500
Enter active: true

Record added with ID 1.
```

The ID is created automatically. Invalid input is rejected. For example, text cannot be entered in a float field.

### Search Records

The program supports these comparison operators:

```text
==  !=  >  <  >=  <=
```

Example search:

```text
Table: employees
Column: salary
Operator: >=
Value: 40000
```

### Sort Records

Records can be sorted in ascending or descending order with Bubble Sort or Merge Sort.

```text
Table: employees
Column: salary
Order: ASC
Algorithm: Merge Sort
```

### Delete and Restore a Record

```text
Enter record ID: 1
Delete record 1? (y/n): y
Record deleted: 1
```

Use `Undo delete` from the database menu to restore the most recently deleted record.

## Supported Commands

Select `Command mode` from the main menu. Type `help` to see the command list.

| Command | Description |
| --- | --- |
| `create database NAME` | Creates a new database |
| `use NAME` | Opens a saved database |
| `create table NAME` | Starts the interactive table creation process |
| `insert into TABLE` | Starts the interactive record insertion process |
| `list TABLE` | Shows table records |
| `find TABLE COLUMN OP VALUE` | Starts the record search process |
| `sort TABLE COLUMN asc` | Starts ascending sort |
| `sort TABLE COLUMN desc` | Starts descending sort |
| `delete TABLE ID` | Starts the record deletion process |
| `backup NAME` | Saves and backs up the active database |
| `help` | Shows available commands |
| `exit` | Saves data and closes CDB |

Some commands ask for more information interactively after the command is entered.

## User Roles

Permissions are stored with bitwise flags.

| Operation | Admin | Editor | Viewer |
| --- | :---: | :---: | :---: |
| Read data | Yes | Yes | Yes |
| Add records | Yes | Yes | No |
| Update records | Yes | Yes | No |
| Delete records | Yes | Yes | No |
| Create tables | Yes | Yes | No |
| Delete tables | Yes | No | No |
| Create backups | Yes | No | No |

## File Format

CDB stores files inside the `data/` directory.

For a database named `company` and a table named `employees`, the files are:

```text
data/company.meta
data/company_employees.schema
data/company_employees.data
data/company_employees.dat
```

### Metadata File

The `.meta` file stores database information and table names:

```text
DATABASE|company
CREATED|2026-08-15 10:30:00
UPDATED|2026-08-15 11:00:00
TABLE_COUNT|1
TABLE|employees
```

### Schema File

The `.schema` file stores column names, types, required states, and the next ID:

```text
TABLE|employees
COLUMN_COUNT|4
NEXT_ID|3
id|INTEGER|1
name|STRING|1
salary|FLOAT|1
active|BOOLEAN|1
```

### Text Record File

The `.data` file stores records in a readable format. Every field starts with a type letter:

```text
RECORD_COUNT|1
RECORD|1
I|1
S|Ahmet Yilmaz
F|42500
B|1
END
```

Type letters are `I` for integer, `F` for float, `C` for character, `S` for string, and `B` for boolean.

### Binary Record File

The `.dat` file stores the same record data in binary form. It begins with the `CDB1` magic value. Binary data is written and read with `fwrite` and `fread`.

CDB writes data to temporary files first. When writing succeeds, it uses `rename` to replace the old file. This reduces the risk of leaving a half-written save file.

## Memory Management

CDB uses dynamic memory because the number of tables, columns, records, and string sizes can change while the program is running.

- `calloc`, `malloc`, and `realloc` allocate and grow memory.
- `free` releases tables, columns, records, strings, indexes, and undo data.
- Records are connected with `next` and `previous` pointers.
- String fields own separate memory blocks.
- The undo stack uses deep copies, so restored data does not point to deleted memory.
- Hash and tree index nodes are released when they are no longer needed.
- Cleanup functions run before the program closes.

## Tests

Run all automatic tests:

```bash
make test
```

The current test suite checks:

- Database creation
- Empty database state
- Table creation
- Duplicate table validation
- Dynamic column memory growth
- Invalid float validation
- Record insertion
- Record deletion
- Deleted record restoration
- Merge Sort
- Database save and load
- Empty database load
- Corrupt file validation
- Hash collision with separate chaining
- Unauthorized delete protection
- Integer, float, and boolean conversions

Example result:

```text
[PASS] Database creation
[PASS] Record insertion
[PASS] Invalid float validation
[PASS] Deleted record restoration

Result: 19 passed, 0 failed
```

The tests use database names beginning with `test_`. They do not delete the normal `company` database.

## Logs and Backups

- Program events are added to `logs/cdb.log` with a date, time, and log level.
- Log levels are `INFO`, `WARNING`, and `ERROR`.
- Backups are stored in the `backups/` directory.
- A backup can be selected and restored from the main menu.

## C Topics Practiced

| C topic | Use in CDB |
| --- | --- |
| Variables and data types | Record fields and menu choices |
| Operators | Search and filter comparisons |
| Conditions | Menus, permissions, and validation |
| Loops | Record traversal and listing |
| Functions | Modular program design |
| Arrays | Commands and temporary input |
| Strings | Database, table, column, and command names |
| Pointers | Database structures and records |
| Pointer arithmetic | Accessing dynamic columns and fields |
| Double pointers | Linked structure operations |
| Struct | Database, table, column, record, and field models |
| Union | Different field values in one structure |
| Enum | Data types, errors, roles, and operations |
| Dynamic memory | Changing table, column, record, and string sizes |
| Linked list | Record storage |
| Stack | Undo system |
| Queue | Operation queue |
| Hash table | Fast ID lookup |
| Tree | Column index operations |
| Recursion | Merge Sort and tree traversal |
| File operations | Permanent data storage |
| Binary files | Fast record storage |
| Function pointer | Comparison and sorting functions |
| Macro | Version, paths, and debug messages |
| Bitwise operations | Role permissions |
| Header files | Module interfaces |
| Preprocessor | Platform and debug checks |
| Makefile | Build and test management |
| Error handling | Input, memory, file, and authorization errors |
| Command mode | Text commands inside the program |

## Screenshots

Create a `screenshots/` directory and add your own terminal screenshots with these names:

```text
screenshots/main-menu.png
screenshots/database-menu.png
screenshots/records.png
screenshots/tests.png
```

After adding the files, the images will appear below on GitHub.

### Main Menu

![CDB main menu](screenshots/main-menu.png)

### Database Menu

![CDB database menu](screenshots/database-menu.png)

### Records

![CDB records](screenshots/records.png)

### Automatic Tests

![CDB test results](screenshots/tests.png)

## Future Improvements

- Add CSV import and export
- Add more automatic tests
- Improve command mode
- Support multiple undo operations
- Add command-line arguments
- Improve input validation