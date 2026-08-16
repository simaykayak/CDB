#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/table.h"
#include "../include/record.h"
#include "../include/index.h"
#include "../include/logger.h"
#include "../include/utils.h"

// Check if a table name already exists
static int table_name_exists(const Database *database, const char *name)
{
    size_t i;

    for (i = 0; i < database->table_count; i++)
    {
        if (strcmp(database->tables[i].name, name) == 0)
        {
            return 1;
        }
    }

    return 0;
}

// Find a table by its name
static Table *find_table(Database *database, const char *name)
{
    size_t i;

    if (database == NULL || name == NULL)
    {
        return NULL;
    }

    for (i = 0; i < database->table_count; i++)
    {
        if (strcmp(database->tables[i].name, name) == 0)
        {
            return &database->tables[i];
        }
    }

    return NULL;
}

// Check if a column name already exists
static int column_name_exists(const Table *table, const char *name, size_t column_count)
{
    size_t i;

    for (i = 0; i < column_count; i++)
    {
        if (strcmp(table->columns[i].name, name) == 0)
        {
            return 1;
        }
    }

    return 0;
}

// Read a column data type from the user
static DataType read_data_type(void)
{
    int choice;

    do
    {
        printf("1. Integer\n");
        printf("2. Float\n");
        printf("3. Character\n");
        printf("4. String\n");
        printf("5. Boolean\n");
        printf("Select type: ");

        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                return TYPE_INTEGER;

            case 2:
                return TYPE_FLOAT;

            case 3:
                return TYPE_CHARACTER;

            case 4:
                return TYPE_STRING;

            case 5:
                return TYPE_BOOLEAN;

            default:
                printf("Invalid type. Try again.\n\n");
                break;
        }

    } while (choice < 1 || choice > 5);

    return TYPE_STRING;
}

// Convert a data type to text
static const char *get_type_name(DataType type)
{
    switch (type)
    {
        case TYPE_INTEGER:
            return "INTEGER";

        case TYPE_FLOAT:
            return "FLOAT";

        case TYPE_CHARACTER:
            return "CHARACTER";

        case TYPE_STRING:
            return "STRING";

        case TYPE_BOOLEAN:
            return "BOOLEAN";

        default:
            return "UNKNOWN";
    }
}

// Create a new table and its first columns
int create_table(Database *database)
{
    char table_name[MAX_NAME_LENGTH];
    char column_name[MAX_NAME_LENGTH];

    int column_count;
    size_t i;

    Table *new_tables;
    Table *new_table;

    if (database == NULL || database->name[0] == '\0')
    {
        printf("Create a database first.\n");
        return 0;
    }

    printf("Enter table name: ");
    scanf("%49s", table_name);

    if (strlen(table_name) == 0)
    {
        printf("Table name cannot be empty.\n");
        return 0;
    }

    if (table_name_exists(database, table_name))
    {
        show_error(ERROR_DUPLICATE_TABLE, table_name);
        return 0;
    }

    printf("Enter column count: ");
    scanf("%d", &column_count);

    if (column_count <= 0)
    {
        printf("Column count must be greater than zero.\n");
        return 0;
    }

    // Grow the table array by one element
    new_tables = realloc(database->tables, (database->table_count + 1) * sizeof(Table));

    if (new_tables == NULL)
    {
        show_error(ERROR_MEMORY_ALLOCATION, NULL);
        return 0;
    }

    database->tables = new_tables;
    new_table = &database->tables[database->table_count];

    memset(new_table, 0, sizeof(Table));
    strcpy(new_table->name, table_name);

    // Create the first column array
    new_table->columns = calloc((size_t)column_count, sizeof(Column));

    if (new_table->columns == NULL)
    {
        show_error(ERROR_MEMORY_ALLOCATION, NULL);
        return 0;
    }

    new_table->column_count = (size_t)column_count;
    new_table->first_record = NULL;
    new_table->last_record = NULL;
    new_table->record_count = 0;
    new_table->next_record_id = 1;

    if (!create_index(new_table))
    {
    free(new_table->columns);
    new_table->columns = NULL;
    show_error(ERROR_MEMORY_ALLOCATION, NULL);
    return 0;
    }

    for (i = 0; i < new_table->column_count; i++)
    {
        do
        {
            printf("\nEnter column %zu name: ", i + 1);
            scanf("%49s", column_name);

            if (column_name_exists(new_table, column_name, i))
            {
                printf("This column name already exists.\n");
            }

        } while (column_name_exists(new_table, column_name, i));

        strcpy(new_table->columns[i].name, column_name);

        new_table->columns[i].type = read_data_type();
        new_table->columns[i].required = true;
    }

    database->table_count++;

    update_database_time(database);

    log_event(LOG_INFO, "TABLE_CREATED", new_table->name);

    printf("\nTable created: %s\n", new_table->name);

    return 1;
}

// Add one new column with realloc
int add_column(Database *database)
{
    char table_name[MAX_NAME_LENGTH];
    char column_name[MAX_NAME_LENGTH];

    Table *table;
    Column *new_columns;

    if (database == NULL || database->name[0] == '\0')
    {
        printf("Create a database first.\n");
        return 0;
    }

    if (database->table_count == 0)
    {
        printf("Create a table first.\n");
        return 0;
    }

    printf("Enter table name: ");
    scanf("%49s", table_name);

    table = find_table(database, table_name);

    if (table == NULL)
    {
        show_error(ERROR_TABLE_NOT_FOUND, table_name);
        return 0;
    }

    // Existing records do not have a value for the new column
    if (table->record_count > 0)
    {
        printf("A column cannot be added while "
            "the table has records.\n");

        return 0;
    }

    printf("Enter new column name: ");
    scanf("%49s", column_name);

    if (strlen(column_name) == 0)
    {
        printf("Column name cannot be empty.\n");
        return 0;
    }

    if (column_name_exists(table, column_name, table->column_count))
    {
        printf("This column name already exists.\n");
        return 0;
    }

    // Grow the column array by one element
    new_columns = realloc(table->columns, (table->column_count + 1) * sizeof(Column));

    if (new_columns == NULL)
    {
        show_error(ERROR_MEMORY_ALLOCATION, NULL);
        return 0;
    }

    table->columns = new_columns;

    strcpy(table->columns[table->column_count].name, column_name);

    table->columns[table->column_count].type = read_data_type();

    table->columns[table->column_count].required = true;

    table->column_count++;

    update_database_time(database);

    log_event(LOG_INFO, "COLUMN_ADDED", column_name);

    printf("Column added: %s\n", column_name);

    return 1;
}

// Delete a table and free its memory
int delete_table(Database *database)
{
    char table_name[MAX_NAME_LENGTH];
    char answer;

    size_t table_index;
    size_t i;

    Table *smaller_tables;

    if (database == NULL || database->table_count == 0)
    {
        printf("There are no tables.\n");
        return 0;
    }

    printf("Enter table name: ");
    scanf("%49s", table_name);

    table_index = database->table_count;

    for (i = 0; i < database->table_count; i++)
    {
        if (strcmp(database->tables[i].name, table_name) == 0)
        {
            table_index = i;
            break;
        }
    }

    if (table_index == database->table_count)
    {
        show_error(ERROR_TABLE_NOT_FOUND, table_name);
        return 0;
    }

    printf("Delete table '%s'? (y/n): ", database->tables[table_index].name);

    scanf(" %c", &answer);

    if (answer != 'y' && answer != 'Y')
    {
        printf("Delete cancelled.\n");
        return 0;
    }

    // Free all records and their values
    free_records(&database->tables[table_index]);

    // Free the column array
    free(database->tables[table_index].columns);

    database->tables[table_index].columns = NULL;
    database->tables[table_index].column_count = 0;

    // Move the remaining tables to the left
    for (i = table_index; i + 1 < database->table_count; i++)
    {
        database->tables[i] = database->tables[i + 1];
    }

    database->table_count--;

    if (database->table_count == 0)
    {
        free(database->tables);
        database->tables = NULL;
    }
    else
    {
        // Shrink the table array
        smaller_tables = realloc(database->tables, database->table_count * sizeof(Table));

        // The old memory is still valid if realloc fails
        if (smaller_tables != NULL)
        {
            database->tables = smaller_tables;
        }
    }

    printf("Table deleted: %s\n", table_name);

    update_database_time(database);

    log_event(LOG_INFO, "TABLE_DELETED", table_name);

    return 1;
}

//Show all tables and columns
void show_tables(const Database *database)
{
    size_t i;
    size_t j;

    if (database == NULL || database->name[0] == '\0')
    {
        printf("Create a database first.\n");
        return;
    }

    if (database->table_count == 0)
    {
        printf("There are no tables.\n");
        return;
    }

    printf("\n--- TABLES ---\n");

    for (i = 0; i < database->table_count; i++)
    {
        printf("\nTable: %s\n", database->tables[i].name);

        printf("Column count: %zu\n", database->tables[i].column_count);

        printf("Record count: %zu\n", database->tables[i].record_count);

        for (j = 0; j < database->tables[i].column_count; j++)
        {
            printf("  %zu. %s - %s\n", j + 1, database->tables[i].columns[j].name, get_type_name(database->tables[i].columns[j].type));
        }
    }
}

// Free all tables, columns and records
void free_tables(Database *database)
{
    size_t i;

    if (database == NULL)
    {
        return;
    }

    for (i = 0; i < database->table_count; i++)
    {
        free_records(&database->tables[i]);

        free(database->tables[i].columns);

        database->tables[i].columns = NULL;
        database->tables[i].column_count = 0;
    }

    free(database->tables);

    database->tables = NULL;
    database->table_count = 0;
}