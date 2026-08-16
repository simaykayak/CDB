#ifndef DATABASE_H
#define DATABASE_H

#include <stdbool.h>
#include <stddef.h>

#define MAX_NAME_LENGTH 50
#define DATE_LENGTH 20

// Supported data types
typedef enum
{
    TYPE_INTEGER,
    TYPE_FLOAT,
    TYPE_CHARACTER,
    TYPE_STRING,
    TYPE_BOOLEAN
} DataType;

// Value of one field
typedef union
{
    int integer_value;
    float float_value;
    char character_value;
    char *string_value;
    bool boolean_value;
} FieldValue;

// One column in a table
typedef struct
{
    char name[MAX_NAME_LENGTH];
    DataType type;
    bool required;
} Column;

// One field in a record
typedef struct
{
    DataType type;
    FieldValue value;
} Field;

// One record in a table
typedef struct Record
{
    unsigned int id;
    Field *fields;

    struct Record *next;
    struct Record *previous;
} Record;

struct HashIndex;

// One table in a database
typedef struct
{
    char name[MAX_NAME_LENGTH];

    Column *columns;
    size_t column_count;

    Record *first_record;
    Record *last_record;
    size_t record_count;

    unsigned int next_record_id;

    struct HashIndex *index;
} Table;

// Main database structure
typedef struct
{
    char name[MAX_NAME_LENGTH];
    char created_at[DATE_LENGTH];
    char updated_at[DATE_LENGTH];

    Table *tables;
    size_t table_count;
} Database;

// Database functions
int create_database(Database *database, const char *name);
void update_database_time(Database *database);
void show_database(const Database *database);

#endif