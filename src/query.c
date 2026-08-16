#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/query.h"
#include "../include/index.h"
#include "../include/logger.h"

#define QUERY_INPUT_LENGTH 200

// A comparison function takes a field an operator and a searched value
// Return values: 1: Match, 0: No match, -1: Invalid search
typedef int (*CompareFunction)(const Field *field, const char *operator_text, const char *search_value);

static void clear_input_buffer(void)
{
    int character;

    while ((character = getchar()) != '\n' && character != EOF)
    {
        /* Clear remaining input. */
    }
}

static int read_line(char *text, size_t size)
{
    size_t length;

    if (fgets(text, size, stdin) == NULL)
    {
        return 0;
    }

    length = strlen(text);

    if (length > 0 && text[length - 1] == '\n')
    {
        text[length - 1] = '\0';
    }
    else
    {
        clear_input_buffer();
        return 0;
    }

    return text[0] != '\0';
}

static const Table *find_table(const Database *database, const char *name)
{
    size_t i;

    for (i = 0; i < database->table_count; i++)
    {
        if (strcmp(database->tables[i].name, name) == 0)
        {
            return &database->tables[i];
        }
    }

    return NULL;
}

static int find_column_index(const Table *table, const char *name)
{
    size_t i;

    for (i = 0; i < table->column_count; i++)
    {
        if (strcmp(table->columns[i].name, name) == 0)
        {
            return (int)i;
        }
    }

    return -1;
}

static int compare_number_values(double left, double right, const char *operator_text)
{
    if (strcmp(operator_text, "==") == 0)
    {
        return left == right;
    }

    if (strcmp(operator_text, "!=") == 0)
    {
        return left != right;
    }

    if (strcmp(operator_text, ">") == 0)
    {
        return left > right;
    }

    if (strcmp(operator_text, "<") == 0)
    {
        return left < right;
    }

    if (strcmp(operator_text, ">=") == 0)
    {
        return left >= right;
    }

    if (strcmp(operator_text, "<=") == 0)
    {
        return left <= right;
    }

    return -1;
}

static int compare_integer(const Field *field, const char *operator_text, const char *search_value)
{
    char *end_pointer;
    long value;

    value = strtol(search_value, &end_pointer, 10);

    if (end_pointer == search_value || *end_pointer != '\0' || value < INT_MIN || value > INT_MAX)
    {
        return -1;
    }

    return compare_number_values(field->value.integer_value, (int)value, operator_text);
}

static int compare_float(const Field *field, const char *operator_text, const char *search_value)
{
    char *end_pointer;
    float value;

    value = strtof(search_value, &end_pointer);

    if (end_pointer == search_value || *end_pointer != '\0')
    {
        return -1;
    }

    return compare_number_values(field->value.float_value, value, operator_text);
}

static int compare_character(const Field *field, const char *operator_text, const char *search_value)
{
    if (strlen(search_value) != 1)
    {
        return -1;
    }

    return compare_number_values(field->value.character_value, search_value[0],  operator_text);
}

static int compare_string(const Field *field, const char *operator_text, const char *search_value)
{
    int result;

    if (strcmp(operator_text, "contains") == 0)
    {
        return strstr(field->value.string_value, search_value) != NULL;
    }

    result = strcmp(field->value.string_value, search_value);

    if (strcmp(operator_text, "==") == 0)
    {
        return result == 0;
    }

    if (strcmp(operator_text, "!=") == 0)
    {
        return result != 0;
    }

    if (strcmp(operator_text, ">") == 0)
    {
        return result > 0;
    }

    if (strcmp(operator_text, "<") == 0)
    {
        return result < 0;
    }

    if (strcmp(operator_text, ">=") == 0)
    {
        return result >= 0;
    }

    if (strcmp(operator_text, "<=") == 0)
    {
        return result <= 0;
    }

    return -1;
}

static int compare_boolean(const Field *field, const char *operator_text, const char *search_value)
{
    bool value;

    if (strcmp(search_value, "true") == 0 || strcmp(search_value, "1") == 0
    )
    {
        value = true;
    }
    else if (strcmp(search_value, "false") == 0 || strcmp(search_value, "0") == 0)
    {
        value = false;
    }
    else
    {
        return -1;
    }

    if (strcmp(operator_text, "==") == 0)
    {
        return field->value.boolean_value == value;
    }

    if (strcmp(operator_text, "!=") == 0)
    {
        return field->value.boolean_value != value;
    }

    return -1;
}

// Select a comparison function for the column type
static CompareFunction get_compare_function(DataType type)
{
    switch (type)
    {
        case TYPE_INTEGER:
            return compare_integer;

        case TYPE_FLOAT:
            return compare_float;

        case TYPE_CHARACTER:
            return compare_character;

        case TYPE_STRING:
            return compare_string;

        case TYPE_BOOLEAN:
            return compare_boolean;

        default:
            return NULL;
    }
}

static void print_field(const Column *column, const Field *field)
{
    switch (column->type)
    {
        case TYPE_INTEGER:
            printf("%d", field->value.integer_value);
            break;

        case TYPE_FLOAT:
            printf("%.2f", field->value.float_value);
            break;

        case TYPE_CHARACTER:
            printf("%c", field->value.character_value);
            break;

        case TYPE_STRING:
            printf("%s", field->value.string_value);
            break;

        case TYPE_BOOLEAN:
            printf("%s", field->value.boolean_value
                    ? "true"
                    : "false");
            break;

        default:
            printf("UNKNOWN");
            break;
    }
}

static void print_record(const Table *table, const Record *record)
{
    size_t i;

    for (i = 0; i < table->column_count; i++)
    {
        printf("%s: ", table->columns[i].name);

        print_field(table->columns + i, record->fields + i);

        printf("\n");
    }

    printf("\n");
}

void search_records(const Database *database)
{
    char table_name[MAX_NAME_LENGTH];
    char column_name[MAX_NAME_LENGTH];
    char operator_text[20];
    char search_value[QUERY_INPUT_LENGTH];

    int column_index;
    int comparison_result;
    int match_count;

    const Table *table;
    const Column *column;
    const Record *record;
    const Field *field;

    CompareFunction compare_function;

    if (database == NULL || database->table_count == 0)
    {
        printf("There are no tables.\n");
        return;
    }

    clear_input_buffer();

    printf("Enter table name: ");

    if (!read_line(table_name, sizeof(table_name)))
    {
        printf("Error: Table name is required.\n");
        return;
    }

    table = find_table(database, table_name);

    if (table == NULL)
    {
        printf("Error: Table not found.\n");
        return;
    }

    if (table->first_record == NULL)
    {
        printf("There are no records.\n");
        return;
    }

    printf("Enter column name: ");

    if (!read_line(column_name, sizeof(column_name)))
    {
        printf("Error: Column name is required.\n");
        return;
    }

    column_index = find_column_index(table, column_name);

    if (column_index == -1)
    {
        printf("Error: Column not found.\n");
        return;
    }

    printf("Supported operators:\n");
    printf("==  !=  >  <  >=  <=  contains\n");
    printf("Enter operator: ");

    if (!read_line(operator_text, sizeof(operator_text)))
    {
        printf("Error: Operator is required.\n");
        return;
    }

    printf("Enter search value: ");

    if (!read_line(search_value, sizeof(search_value)))
    {
        printf("Error: Search value is required.\n");
        return;
    }

    column = table->columns + column_index;

    if (strcmp(operator_text, "contains") == 0 && column->type != TYPE_STRING)
    {
        printf("Error: contains can only be used with strings.\n");

        return;
    }

    compare_function = get_compare_function(column->type);

    if (compare_function == NULL)
    {
        printf("Error: Unsupported data type.\n");
        return;
    }

    printf("\n--- SEARCH RESULTS ---\n\n");

    match_count = 0;
    record = table->first_record;

    while (record != NULL)
    {
        field = record->fields + column_index;

        // Call the selected function through the function pointer
        comparison_result = compare_function(field, operator_text, search_value);

        if (comparison_result == -1)
        {
            printf("Error: Invalid operator or search value.\n");

            return;
        }

        if (comparison_result == 1)
        {
            print_record(table, record);
            match_count++;
        }

        record = record->next;
    }

    if (match_count == 0)
    {
        printf("No matching records found.\n");
    }
    else
    {
        printf("Match count: %d\n", match_count);
    }

    log_event(LOG_INFO, "RECORDS_SEARCHED", table->name);
}


// Function pointer type for field comparison
typedef int (*FieldCompareFunction)(const Field *first, const Field *second);

static Table *find_table_for_sort(Database *database, const char *name)
{
    size_t i;

    for (i = 0; i < database->table_count; i++)
    {
        if (strcmp(database->tables[i].name, name) == 0)
        {
            return &database->tables[i];
        }
    }

    return NULL;
}

static int find_sort_column_index(const Table *table, const char *name)
{
    size_t i;

    for (i = 0; i < table->column_count; i++)
    {
        if (strcmp(table->columns[i].name, name) == 0)
        {
            return (int)i;
        }
    }

    return -1;
}

static int sort_compare_integer(const Field *first, const Field *second)
{
    if (first->value.integer_value < second->value.integer_value)
    {
        return -1;
    }

    if (first->value.integer_value > second->value.integer_value)
    {
        return 1;
    }

    return 0;
}

static int sort_compare_float(const Field *first, const Field *second)
{
    if (first->value.float_value < second->value.float_value)
    {
        return -1;
    }

    if (first->value.float_value > second->value.float_value)
    {
        return 1;
    }

    return 0;
}

static int sort_compare_character(const Field *first, const Field *second)
{
    if (first->value.character_value < second->value.character_value)
    {
        return -1;
    }

    if (first->value.character_value > second->value.character_value)
    {
        return 1;
    }

    return 0;
}

static int sort_compare_string(const Field *first, const Field *second)
{
    return strcmp(first->value.string_value, second->value.string_value);
}

static int sort_compare_boolean(const Field *first, const Field *second)
{
    if (first->value.boolean_value == second->value.boolean_value)
    {
        return 0;
    }

    return first->value.boolean_value ? 1 : -1;
}

static FieldCompareFunction get_sort_compare_function(DataType type)
{
    switch (type)
    {
        case TYPE_INTEGER:
            return sort_compare_integer;

        case TYPE_FLOAT:
            return sort_compare_float;

        case TYPE_CHARACTER:
            return sort_compare_character;

        case TYPE_STRING:
            return sort_compare_string;

        case TYPE_BOOLEAN:
            return sort_compare_boolean;

        default:
            return NULL;
    }
}

// Swap record data without changing list links
static void swap_record_data(Record *first, Record *second)
{
    unsigned int temporary_id;
    Field *temporary_fields;

    temporary_id = first->id;
    first->id = second->id;
    second->id = temporary_id;

    temporary_fields = first->fields;
    first->fields = second->fields;
    second->fields = temporary_fields;
}

// Sort the list with Bubble Sort
static void bubble_sort(Table *table, size_t column_index, FieldCompareFunction compare_function, int direction)
{
    int swapped;
    int comparison;

    Record *current;

    if (table->first_record == NULL)
    {
        return;
    }

    do
    {
        swapped = 0;
        current = table->first_record;

        while (current->next != NULL)
        {
            comparison = compare_function(current->fields + column_index, current->next->fields + column_index);

            // ASC direction is 1, DESC direction is -1
            if (comparison * direction > 0)
            {
                swap_record_data(current, current->next);

                swapped = 1;
            }

            current = current->next;
        }

    } while (swapped);
}

// Split a linked list into two parts
static Record *split_list(Record *first)
{
    Record *slow;
    Record *fast;
    Record *second;

    slow = first;
    fast = first->next;

    while (fast != NULL)
    {
        fast = fast->next;

        if (fast != NULL)
        {
            slow = slow->next;
            fast = fast->next;
        }
    }

    second = slow->next;
    slow->next = NULL;

    if (second != NULL)
    {
        second->previous = NULL;
    }

    return second;
}

// Merge two sorted lists
// This function uses recursion
static Record *merge_lists(Record *first, Record *second, size_t column_index, FieldCompareFunction compare_function, int direction)
{
    int comparison;
    Record *result;

    if (first == NULL)
    {
        return second;
    }

    if (second == NULL)
    {
        return first;
    }

    comparison = compare_function(first->fields + column_index, second->fields + column_index);

    if (comparison * direction <= 0)
    {
        result = first;

        result->next = merge_lists(first->next, second, column_index, compare_function, direction);
    }
    else
    {
        result = second;

        result->next = merge_lists(first, second->next, column_index, compare_function, direction);
    }

    if (result->next != NULL)
    {
        result->next->previous = result;
    }

    result->previous = NULL;

    return result;
}

// Recursive Merge Sort
static Record *merge_sort(Record *first, size_t column_index, FieldCompareFunction compare_function, int direction)
{
    Record *second;

    if (first == NULL || first->next == NULL)
    {
        return first;
    }

    second = split_list(first);

    first = merge_sort(first, column_index, compare_function, direction);

    second = merge_sort(second, column_index, compare_function, direction);

    return merge_lists(first, second, column_index, compare_function, direction);
}

// Rebuild previous pointers and find the last record
static void rebuild_list_links(Table *table)
{
    Record *current;
    Record *previous;

    current = table->first_record;
    previous = NULL;

    while (current != NULL)
    {
        current->previous = previous;

        previous = current;
        current = current->next;
    }

    table->last_record = previous;
}

void sort_records(Database *database)
{
    char table_name[MAX_NAME_LENGTH];
    char column_name[MAX_NAME_LENGTH];
    char order[10];

    int algorithm;
    int column_index;
    int direction;

    Table *table;
    FieldCompareFunction compare_function;

    if (database == NULL || database->table_count == 0)
    {
        printf("There are no tables.\n");
        return;
    }

    printf("Enter table name: ");
    scanf("%49s", table_name);

    table = find_table_for_sort(database, table_name);

    if (table == NULL)
    {
        printf("Error: Table not found.\n");
        return;
    }

    if (table->record_count < 2)
    {
        printf("At least two records are required.\n");
        return;
    }

    printf("Enter column name: ");
    scanf("%49s", column_name);

    column_index = find_sort_column_index(table, column_name);

    if (column_index == -1)
    {
        printf("Error: Column not found.\n");
        return;
    }

    printf("Enter order (ASC/DESC): ");
    scanf("%9s", order);

    if (
        strcmp(order, "ASC") == 0 ||
        strcmp(order, "asc") == 0
    )
    {
        direction = 1;
    }
    else if (
        strcmp(order, "DESC") == 0 ||
        strcmp(order, "desc") == 0
    )
    {
        direction = -1;
    }
    else
    {
        printf("Error: Invalid sort order.\n");
        return;
    }

    printf("1. Bubble Sort\n");
    printf("2. Merge Sort\n");
    printf("Select algorithm: ");
    scanf("%d", &algorithm);

    compare_function = get_sort_compare_function(table->columns[column_index].type);

    if (compare_function == NULL)
    {
        printf("Error: Unsupported data type.\n");
        return;
    }

    switch (algorithm)
    {
        case 1:
            bubble_sort(table, (size_t)column_index, compare_function, direction);

            if (!rebuild_index(table))
            {
                printf("Error:Record index could not be rebuilt.\n");
                return;
            }
            update_database_time(database);

            log_event(LOG_INFO, "RECORDS_SORTED", table->name);

            printf("Records sorted with Bubble Sort.\n");
            break;

        case 2:
            table->first_record = merge_sort(table->first_record, (size_t)column_index, compare_function, direction);

            rebuild_list_links(table);

            if (!rebuild_index(table))
            {
                printf("Error: Record index could not be rebuilt.\n");
                return;
            }

            update_database_time(database);

            log_event(LOG_INFO, "RECORDS_SORTED", table->name);

            printf("Records sorted with Merge Sort.\n");
            break;

        default:
            printf("Error: Invalid algorithm.\n");
            return;
    }
}