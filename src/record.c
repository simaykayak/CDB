#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/record.h"
#include "../include/utils.h"
#include "../include/index.h"
#include "../include/logger.h"

#define RECORD_INPUT_LENGTH 200

static void print_field(const Column *column, const Field *field);

typedef struct UndoNode
{
  char database_name[MAX_NAME_LENGTH];
  char table_name[MAX_NAME_LENGTH];

  Record *record;

  DataType *field_types;
  size_t field_count;

  struct UndoNode *next;
} UndoNode;

static UndoNode *undo_top = NULL;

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

static const Table *find_table_const(const Database *database, const char *name)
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

static int id_exists(const Table *table, unsigned int id)
{
  return find_record_by_id(table, id) != NULL;
}

static void detach_record(Table *table, Record *record)
{
  if (record->previous == NULL)
    table->first_record = record->next;
  else
    record->previous->next = record->next;

  if (record->next == NULL)
    table->last_record = record->previous;
  else
    record->next->previous = record->previous;

  record->previous = NULL;
  record->next = NULL;
}

static void free_new_record(Record *record, const Table *table)
{
  size_t i;
  Field *field;
  const Column *column;

  if (record == NULL)
  {
    return;
  }

  if (record->fields != NULL && table != NULL)
  {
    for (i = 0; i < table->column_count; i++)
    {

      field = record->fields + i;
      column = table->columns + i;

      if (column->type == TYPE_STRING)
      {
        free(field->value.string_value);
        field->value.string_value = NULL;
      }
    }

    free(record->fields);
  }

  free(record);
}

static void insert_at_beginning(Record **first, Record **last, Record *new_record)
{
  new_record->previous = NULL;
  new_record->next = *first;

  if (*first == NULL)
  {
    *last = new_record;
  } else {
    (*first)->previous = new_record;
  }

  *first = new_record;
}

static void insert_at_end(Record **first, Record **last, Record *new_record)
{
  new_record->next = NULL;
  new_record->previous = *last;

  if (*last == NULL)
  {
    *first = new_record;
  } else {
    (*last)->next = new_record;
  }

  *last = new_record;
}

static int insert_after_id(Table *table, Record *new_record, unsigned int previous_id)
{
  Record *current;

  current = table->first_record;

  while (current != NULL)
  {
    if (current->id == previous_id)
    {
      new_record->previous = current;
      new_record->next = current->next;

      if (current->next != NULL)
      {
        current->next->previous = new_record;
      } else {
        table->last_record = new_record;
      }

      current->next = new_record;

      return 1;
    }

    current = current->next;
  }

  return 0;
}

int add_record(Database *database)
{
  char table_name[MAX_NAME_LENGTH];
  char input[RECORD_INPUT_LENGTH];

  size_t i;

  Table *table;
  Column *column;
  Field *field;
  Record *record;

  int input_result;
  int position_choice;
  int previous_id;

  if (database == NULL || database->table_count == 0)
  {
    printf("Create a table first.\n");
    return 0;
  }

  clear_input_buffer();

  printf("Enter table name: ");
  input_result = read_line(table_name, sizeof(table_name));

  if (input_result <= 0)
  {
    printf("Error: Table name is required.\n");
    return 0;
  }

  table = find_table(database, table_name);

  if (table == NULL)
  {
    show_error(ERROR_TABLE_NOT_FOUND, table_name);
    return 0;
  }

  record = calloc(1, sizeof(Record));

  if (record == NULL)
  {
    show_error(ERROR_MEMORY_ALLOCATION, NULL);
    return 0;
  }

  record->fields = calloc(table->column_count, sizeof(Field));

  if (record->fields == NULL)
  {
    free(record);
    show_error(ERROR_MEMORY_ALLOCATION, NULL);
    return 0;
  }

  while (id_exists(table, table->next_record_id))
  {
    table->next_record_id++;
  }

  record->id = table->next_record_id;

  for (i = 0; i < table->column_count; i++)
  {

    column = table->columns + i;
    field = record->fields + i;

    field->type = column->type;

    if (strcmp(column->name, "id") == 0)
    {
      if (column->type != TYPE_INTEGER)
      {
        printf("Error: The id column must be INTEGER.\n");

        free_new_record(record, table);
        return 0;
      }

      field->value.integer_value = (int)record->id;
      continue;
    }

    printf("Enter %s: ", column->name);
    input_result = read_line(input, sizeof(input));

    if (input_result == -1)
    {
      printf("Error: %s is too long.\n", column->name);

      free_new_record(record, table);
      return 0;
    }

    if (input_result == 0 && column->required)
    {
      printf("Error: %s is required.\n", column->name);

      free_new_record(record, table);
      return 0;
    }

    switch (column->type)
    {
    case TYPE_INTEGER:
      if (!parse_integer(input, &field->value.integer_value)) 
      {
        printf("Error: %s must be an integer.\n", column->name);

        free_new_record(record, table);
        return 0;
      }

      break;

    case TYPE_FLOAT:
      if (!parse_float(input, &field->value.float_value))
      {
        printf("Error: %s must be a number.\n", column->name);

        free_new_record(record, table);
        return 0;
      }

      break;

    case TYPE_CHARACTER:
      if (strlen(input) != 1)
      {
        printf("Error: %s must be one character.\n", column->name);

        free_new_record(record, table);
        return 0;
      }

      field->value.character_value = input[0];
      break;

    case TYPE_STRING:
      field->value.string_value = malloc(strlen(input) + 1);

      if (field->value.string_value == NULL)
      {
        show_error(ERROR_MEMORY_ALLOCATION, NULL);

        free_new_record(record, table);
        return 0;
      }

      strcpy(field->value.string_value, input);
      break;

    case TYPE_BOOLEAN:
      if (!parse_boolean(input, &field->value.boolean_value))
      {
        printf("Error: %s must be true, false, 1 or 0.\n", column->name);

        free_new_record(record, table);
        return 0;
      }

      break;

    default:
      show_error(ERROR_INVALID_DATA_TYPE, column->name);

      free_new_record(record, table);
      return 0;
    }
  }

  printf("\nSelect record position:\n");
  printf("1. Beginning\n");
  printf("2. End\n");
  printf("3. After an ID\n");
  printf("Enter your choice: ");

  input_result = read_line(input, sizeof(input));
  if (input_result <= 0 || !parse_integer(input, &position_choice))
  {
    printf("Error: Invalid position.\n");
    free_new_record(record, table);
    return 0;
  }

  switch (position_choice)
  {
  case 1:
    insert_at_beginning(&table->first_record, &table->last_record, record);
    break;

  case 2:
    insert_at_end(&table->first_record, &table->last_record, record);
    break;

  case 3:
    if (table->first_record == NULL)
    {
      printf("Error: The table has no records.\n");

      free_new_record(record, table);
      return 0;
    }

    printf("Enter previous record ID: ");
    input_result = read_line(input, sizeof(input));

    if (input_result <= 0 || !parse_integer(input, &previous_id) || previous_id <= 0)
    {
      printf("Error: Invalid ID.\n");
      free_new_record(record, table);
      return 0;
    }

    if (!insert_after_id(table, record, (unsigned int)previous_id))
    {
      printf("Error: Record ID not found.\n");
      free_new_record(record, table);
      return 0;
    }

    break;

  default:
    printf("Error: Invalid position.\n");
    free_new_record(record, table);
    return 0;
  }

  if (!add_record_to_index(table, record))
  {
    detach_record(table, record);
    free_new_record(record, table);
    printf("Error: Recordindexcouldnotbecreated.\n");
    return 0;
  }

  table->record_count++;
  table->next_record_id++;

  update_database_time(database);

  if (!enqueue_operation(OPERATION_ADD, table->name, record->id)) 
  {
    printf("Warning: Operation could not be added to the queue.\n");
    log_record_event(LOG_WARNING, "QUEUE_ADD_FAILED", table->name, record->id);
  }

  log_record_event(LOG_INFO, "RECORD_ADDED", table->name, record->id);

  printf("Record added with ID %u.\n", record->id);
  return 1;
}

static void restore_old_field(Field *field, Field *old_field, DataType type)
{
  if (type == TYPE_STRING)
  {
    free(field->value.string_value);
    field->value.string_value = old_field->value.string_value;
    old_field->value.string_value = NULL;
  } else {
    *field = *old_field;
  }
}

int update_record(Database *database)
{
  char table_name[MAX_NAME_LENGTH];
  char input[RECORD_INPUT_LENGTH];

  int input_result;
  int record_id;
  int column_choice;

  size_t i;
  size_t column_index;

  Table *table;
  Record *record;
  Column *column;
  Field *field;

  Field old_field;
  Field new_field;

  char *old_string_copy;

  if (database == NULL || database->table_count == 0)
  {
    printf("There are no tables.\n");
    return 0;
  }

  clear_input_buffer();

  printf("Enter table name: ");

  input_result = read_line(table_name, sizeof(table_name));

  if (input_result <= 0)
  {
    printf("Error: Table name is required.\n");
    return 0;
  }

  table = find_table(database, table_name);

  if (table == NULL)
  {
    show_error(ERROR_TABLE_NOT_FOUND, table_name);
    return 0;
  }

  if (table->first_record == NULL)
  {
    printf("There are no records.\n");
    return 0;
  }

  printf("Enter record ID: ");

  input_result = read_line(input, sizeof(input));

  if (input_result <= 0 || !parse_integer(input, &record_id) || record_id <= 0)
  {
    printf("Error: Invalid ID.\n");
    return 0;
  }

  record = find_record_by_id(table, (unsigned int)record_id);

  if (record == NULL)
  {
    show_error(ERROR_RECORD_NOT_FOUND, input);
    return 0;
  }

  printf("\n--- CURRENT RECORD ---\n");

  for (i = 0; i < table->column_count; i++)
  {
    column = table->columns + i;
    field = record->fields + i;

    printf("%zu. %s: ", i + 1, column->name);
    print_field(column, field);
    printf("\n");
  }

  printf("\nSelect column number: ");

  input_result = read_line(input, sizeof(input));

  if (input_result <= 0 || !parse_integer(input, &column_choice) || column_choice < 1 || (size_t)column_choice > table->column_count)
  {
    printf("Error: Invalid column number.\n");
    return 0;
  }

  column_index = (size_t)(column_choice - 1);
  column = table->columns + column_index;
  field = record->fields + column_index;

  if (strcmp(column->name, "id") == 0)
  {
    printf("Error: The id field cannot be changed.\n");
    return 0;
  }

  old_field = *field;
  old_string_copy = NULL;

  if (column->type == TYPE_STRING)
  {
    old_string_copy = malloc(strlen(field->value.string_value) + 1);

    if (old_string_copy == NULL)
    {
      show_error(ERROR_MEMORY_ALLOCATION, NULL);
      return 0;
    }

    strcpy(old_string_copy, field->value.string_value);

    old_field.value.string_value = old_string_copy;
  }

  new_field.type = column->type;
  new_field.value.string_value = NULL;

  printf("Enter new value for %s: ", column->name);

  input_result = read_line(input, sizeof(input));

  if (input_result == -1)
  {
    printf("Error: The new value is too long.\n");
    restore_old_field(field, &old_field, column->type);
    return 0;
  }

  if (input_result == 0 && column->required)
  {
    printf("Error: %s is required.\n", column->name);
    restore_old_field(field, &old_field, column->type);
    return 0;
  }

  switch (column->type)
  {
  case TYPE_INTEGER:
    if (!parse_integer(input, &new_field.value.integer_value))
    {
      printf("Error: %s must be an integer.\n", column->name);

      restore_old_field(field, &old_field, column->type);
      return 0;
    }

    break;

  case TYPE_FLOAT:
    if (!parse_float(input, &new_field.value.float_value))
    {
      printf("Error: %s must be a number.\n", column->name);

      restore_old_field(field, &old_field, column->type);
      return 0;
    }

    break;

  case TYPE_CHARACTER:
    if (strlen(input) != 1)
    {
      printf("Error: %s must be one character.\n", column->name);

      restore_old_field(field, &old_field, column->type);
      return 0;
    }

    new_field.value.character_value = input[0];
    break;

  case TYPE_STRING:
    new_field.value.string_value = malloc(strlen(input) + 1);

    if (new_field.value.string_value == NULL)
    {
      show_error(ERROR_MEMORY_ALLOCATION, NULL);

      restore_old_field(field, &old_field, column->type);
      return 0;
    }

    strcpy(new_field.value.string_value, input);

    break;

  case TYPE_BOOLEAN:
    if (!parse_boolean(input, &new_field.value.boolean_value))
    {
      printf("Error: %s must be true, false, 1 or 0.\n", column->name);

      restore_old_field(field, &old_field, column->type);
      return 0;
    }

    break;

  default:
    show_error(ERROR_INVALID_DATA_TYPE, column->name);
    restore_old_field(field, &old_field, column->type);
    return 0;
  }

  if (column->type == TYPE_STRING)
  {
    free(field->value.string_value);
  }

  *field = new_field;

  free(old_string_copy);

  update_database_time(database);

  if (!enqueue_operation(OPERATION_UPDATE, table->name, record->id)) 
  {
    printf("Warning: Operation could not be added to the queue.\n");
    log_record_event(LOG_WARNING, "QUEUE_UPDATE_FAILED", table->name, record->id);
  }

  log_record_event(LOG_INFO, "RECORD_UPDATED", table->name, record->id);


  printf("Record updated successfully.\n");

  return 1;
}

static void free_undo_record(Record *record, const DataType *field_types, size_t field_count)
{
  size_t i;

  if (record == NULL)
  {
    return;
  }

  if (record->fields != NULL)
  {
    for (i = 0; i < field_count; i++)
    {
      if (field_types[i] == TYPE_STRING)
      {
        free(record->fields[i].value.string_value);
      }
    }

    free(record->fields);
  }

  free(record);
}

static int push_deleted_record(const Database *database, const Table *table, const Record *record)
{
  size_t i;
  size_t j;

  UndoNode *new_node;
  Record *record_copy;

  if (database == NULL || table == NULL || record == NULL)
  {
    return 0;
  }

  new_node = calloc(1, sizeof(UndoNode));

  if (new_node == NULL)
  {
    return 0;
  }

  record_copy = calloc(1, sizeof(Record));

  if (record_copy == NULL)
  {
    free(new_node);
    return 0;
  }

  record_copy->fields = calloc(table->column_count, sizeof(Field));

  if (record_copy->fields == NULL)
  {
    free(record_copy);
    free(new_node);
    return 0;
  }

  new_node->field_types = calloc(table->column_count, sizeof(DataType));

  if (new_node->field_types == NULL)
  {
    free(record_copy->fields);
    free(record_copy);
    free(new_node);
    return 0;
  }

  strcpy(new_node->database_name, database->name);
  strcpy(new_node->table_name, table->name);

  new_node->record = record_copy;
  new_node->field_count = table->column_count;

  record_copy->id = record->id;
  record_copy->previous = NULL;
  record_copy->next = NULL;

  for (i = 0; i < table->column_count; i++)
  {
    new_node->field_types[i] = table->columns[i].type;

    record_copy->fields[i] = record->fields[i];

    if (table->columns[i].type == TYPE_STRING)
    {
      record_copy->fields[i].value.string_value = malloc(strlen(record->fields[i].value.string_value) + 1);

      if (record_copy->fields[i].value.string_value == NULL)
      {
        for (j = 0; j < i; j++)
        {
          if (new_node->field_types[j] == TYPE_STRING)
          {
            free(record_copy->fields[j].value.string_value);
          }
        }

        free(new_node->field_types);
        free(record_copy->fields);
        free(record_copy);
        free(new_node);

        return 0;
      }

      strcpy(record_copy->fields[i].value.string_value, record->fields[i].value.string_value);
    }
  }

  new_node->next = undo_top;
  undo_top = new_node;

  return 1;
}

int undo_last_delete(Database *database)
{
  size_t i;

  Table *table;
  Record *record;
  UndoNode *old_top;

  if (undo_top == NULL)
  {
    printf("There is no deleted record to restore.\n");
    return 0;
  }

  if (strcmp(database->name, undo_top->database_name) != 0)
  {
    printf("Error: The deleted record belongs to another database.\n");
    return 0;
  }

  table = find_table(database, undo_top->table_name);

  if (table == NULL)
  {
    printf("Error: The original table no longer exists.\n");

    return 0;
  }

  if (table->column_count != undo_top->field_count)
  {
    printf("Error: The table structure has changed.\n");
    return 0;
  }

  for (i = 0; i < table->column_count; i++)
  {
    if (table->columns[i].type != undo_top->field_types[i])
    {
      printf("Error: The table structure has changed.\n");

      return 0;
    }
  }

  if (id_exists(table, undo_top->record->id))
  {
    show_error(ERROR_DUPLICATE_RECORD_ID, NULL);
    return 0;
  }

  old_top = undo_top;
  undo_top = undo_top->next;

  record = old_top->record;

  if (!add_record_to_index(table, record))
  {
  undo_top = old_top;
  printf("Error: Record index could not be created.\n");
  return 0;
  }

  record->previous = table->last_record;
  record->next = NULL;

  if (table->last_record == NULL)
  {
    table->first_record = record;
  } else {
    table->last_record->next = record;
  }

  table->last_record = record;
  table->record_count++;

  update_database_time(database);

  if (record->id >= table->next_record_id)
  {
    table->next_record_id = record->id + 1;
  }

  printf("Record restored with ID %u.\n", record->id);

  log_record_event(LOG_INFO, "RECORD_RESTORED", table->name, record->id);

  free(old_top->field_types);
  free(old_top);

  return 1;
}

void free_undo_stack(void)
{
  UndoNode *current;
  UndoNode *next_node;

  current = undo_top;

  while (current != NULL) {
    next_node = current->next;

    free_undo_record(current->record, current->field_types, current->field_count);

    free(current->field_types);
    free(current);

    current = next_node;
  }

  undo_top = NULL;
}

int delete_record(Database *database)
{
  char table_name[MAX_NAME_LENGTH];
  char input[RECORD_INPUT_LENGTH];
  char answer;

  int record_id;
  int input_result;

  Table *table;
  Record *record;

  if (database == NULL || database->table_count == 0)
  {
    printf("There are no tables.\n");
    return 0;
  }

  clear_input_buffer();

  printf("Enter table name: ");
  input_result = read_line(table_name, sizeof(table_name));

  if (input_result <= 0)
  {
    printf("Error: Table name is required.\n");
    return 0;
  }

  table = find_table(database, table_name);

  if (table == NULL)
  {
    show_error(ERROR_TABLE_NOT_FOUND, table_name);
    return 0;
  }

  if (table->first_record == NULL)
  {
    printf("There are no records.\n");
    return 0;
  }

  printf("Enter record ID: ");
  input_result = read_line(input, sizeof(input));

  if (input_result <= 0 || !parse_integer(input, &record_id) || record_id <= 0)
  {
    printf("Error: Invalid ID.\n");
    return 0;
  }

  record = find_record_by_id(table, (unsigned int)record_id);

  if (record == NULL)
  {
    show_error(ERROR_RECORD_NOT_FOUND, input);
    return 0;
  }

  printf("Delete record %u? (y/n): ", record->id);

  input_result = read_line(input, sizeof(input));

  if (input_result <= 0 || strlen(input) != 1)
  {
    printf("Delete cancelled.\n");
    return 0;
  }

  answer = input[0];

  if (answer != 'y' && answer != 'Y')
  {
    printf("Delete cancelled.\n");
    return 0;
  }

  if (!push_deleted_record(database, table, record))
  {
    printf("Error: Record could not be saved for undo.\n");
    return 0;
  }

  remove_record_from_index(table, record->id);

  if (record->previous == NULL)
  {
    table->first_record = record->next;
  } else {
    record->previous->next = record->next;
  }

  if (record->next == NULL)
  {
    table->last_record = record->previous;
  } else {
    record->next->previous = record->previous;
  }

  free_new_record(record, table);

  table->record_count--;

  update_database_time(database);

  if (!enqueue_operation(OPERATION_DELETE, table->name, (unsigned int)record_id)) 
  {
    printf("Warning: Operation could not be added to the queue.\n");
    log_record_event(LOG_WARNING, "QUEUE_DELETE_FAILED", table->name, (unsigned int)record_id);
  }

  log_record_event(LOG_INFO, "RECORD_DELETED", table->name, (unsigned int)record_id);

  printf("Record deleted: %d\n", record_id);

  return 1;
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
    printf("%s", field->value.boolean_value ? "true" : "false");
    break;

  default:
    printf("UNKNOWN");
    break;
  }
}

static void print_record_row(const Table *table, const Record *record)
{
  size_t i;

  const Column *column;
  const Field *field;

  for (i = 0; i < table->column_count; i++)
  {

    column = table->columns + i;
    field = record->fields + i;

    print_field(column, field);

    if (i + 1 < table->column_count)
    {
      printf(" | ");
    }
  }

  printf("\n");
}

static void print_column_names(const Table *table)
{
  size_t i;

  for (i = 0; i < table->column_count; i++)
  {
    printf("%s", table->columns[i].name);

    if (i + 1 < table->column_count)
    {
      printf(" | ");
    }
  }

  printf("\n");

  for (i = 0; i < table->column_count; i++)
  {
    printf("------------");
  }

  printf("\n");
}

static const Record *find_page_start(const Table *table, size_t page_number, size_t page_size)
{
  size_t skip_count;
  size_t i;

  const Record *record;

  skip_count = (page_number - 1) * page_size;
  record = table->first_record;

  for (i = 0; i < skip_count && record != NULL; i++)
  {
    record = record->next;
  }

  return record;
}

void show_records(const Database *database)
{
  char table_name[MAX_NAME_LENGTH];
  char input[RECORD_INPUT_LENGTH];
  char command;

  int input_result;
  int page_size_input;

  size_t page_size;
  size_t current_page;
  size_t total_pages;
  size_t shown_count;

  const Table *table;
  const Record *record;

  if (database == NULL || database->table_count == 0)
  {
    printf("There are no tables.\n");
    return;
  }

  clear_input_buffer();

  printf("Enter table name: ");

  input_result = read_line(table_name, sizeof(table_name));

  if (input_result <= 0)
  {
    printf("Error: Table name is required.\n");
    return;
  }

  table = find_table_const(database, table_name);

  if (table == NULL)
  {
    show_error(ERROR_TABLE_NOT_FOUND, table_name);
    return;
  }

  if (table->first_record == NULL)
  {
    printf("There are no records.\n");
    return;
  }

  printf("Enter records per page: ");

  input_result = read_line(input, sizeof(input));

  if (input_result <= 0 || !parse_integer(input, &page_size_input) || page_size_input <= 0)
  {
    printf("Error: Invalid page size.\n");
    return;
  }

  page_size = (size_t)page_size_input;

  total_pages = (table->record_count + page_size - 1) / page_size;

  current_page = 1;

  while (1)
  {
    printf("\n--- PAGE %zu / %zu ---\n\n", current_page, total_pages);

    print_column_names(table);

    record = find_page_start(table, current_page, page_size);

    shown_count = 0;

    while (record != NULL && shown_count < page_size)
    {
      print_record_row(table, record);

      record = record->next;
      shown_count++;
    }

    printf("\n[N] Next\n");
    printf("[P] Previous\n");
    printf("[Q] Quit\n");
    printf("Enter command: ");

    input_result = read_line(input, sizeof(input));

    if (input_result <= 0 || strlen(input) != 1)
    {
      printf("Invalid command.\n");
      continue;
    }

    command = (char)toupper((unsigned char)input[0]);

    switch (command)
    {
    case 'N':
      if (current_page < total_pages)
      {
        current_page++;
      } else {
        printf("This is the last page.\n");
      }

      break;

    case 'P':
      if (current_page > 1)
      {
        current_page--;
      } else {
        printf("This is the first page.\n");
      }

      break;

    case 'Q':
      printf("Closing record list...\n");
      return;

    default:
      printf("Invalid command.\n");
      break;
    }
  }
}

void free_records(Table *table)
{
  size_t i;

  Record *record;
  Record *next_record;

  Field *field;
  Column *column;

  if (table == NULL)
  {
    return;
  }

  record = table->first_record;

  while (record != NULL)
  {
    next_record = record->next;

    for (i = 0; i < table->column_count; i++)
    {
      column = table->columns + i;
      field = record->fields + i;

      if (column->type == TYPE_STRING)
      {
        free(field->value.string_value);
        field->value.string_value = NULL;
      }
    }

    free(record->fields);
    free(record);

    record = next_record;
  }

  table->first_record = NULL;
  table->last_record = NULL;
  table->record_count = 0;

  free_index(table);
}