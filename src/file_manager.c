#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../include/file_manager.h"
#include "../include/table.h"
#include "../include/utils.h"
#include "../include/index.h"
#include "../include/logger.h"

#define PATH_LENGTH 200

static const char *type_name(DataType type)
{
  switch (type)
  {
  case TYPE_INTEGER: return "INTEGER";
  case TYPE_FLOAT: return "FLOAT";
  case TYPE_CHARACTER: return "CHARACTER";
  case TYPE_STRING: return "STRING";
  case TYPE_BOOLEAN: return "BOOLEAN";
  }
  return "UNKNOWN";
}

static int parse_type_name(const char *name, DataType *type)
{
  if (strcmp(name, "INTEGER") == 0) *type = TYPE_INTEGER;
  else if (strcmp(name, "FLOAT") == 0) *type = TYPE_FLOAT;
  else if (strcmp(name, "CHARACTER") == 0) *type = TYPE_CHARACTER;
  else if (strcmp(name, "STRING") == 0) *type = TYPE_STRING;
  else if (strcmp(name, "BOOLEAN") == 0) *type = TYPE_BOOLEAN;
  else return 0;
  return 1;
}

static void make_path(char *path, const char *db, const char *table, const char *extension)
{
  if (table == NULL)
    snprintf(path, PATH_LENGTH, DEFAULT_DATA_DIRECTORY PATH_SEPARATOR "%s.%s", db, extension);
  else
    snprintf(path, PATH_LENGTH, DEFAULT_DATA_DIRECTORY PATH_SEPARATOR "%s_%s.%s", db, table, extension);
}

static int finish_save(FILE *file, const char *temp_path, const char *final_path)
{
  if (fclose(file) != 0)
  {
    remove(temp_path);
    return 0;
  }

  remove(final_path);
  if (rename(temp_path, final_path) != 0)
  {
    remove(temp_path);
    return 0;
  }
  return 1;
}

static int save_schema(const Database *database, const Table *table)
{
  char path[PATH_LENGTH], temp_path[PATH_LENGTH];
  size_t i;
  FILE *file;

  make_path(path, database->name, table->name, "schema");
  snprintf(temp_path, PATH_LENGTH, "%s.tmp", path);
  file = fopen(temp_path, "w");
  if (file == NULL)
    return 0;

  fprintf(file, "TABLE|%s\n", table->name);
  fprintf(file, "COLUMN_COUNT|%zu\n", table->column_count);
  fprintf(file, "NEXT_ID|%u\n", table->next_record_id);
  for (i = 0; i < table->column_count; i++)
    fprintf(file, "%s|%s|%d\n", table->columns[i].name, type_name(table->columns[i].type), table->columns[i].required ? 1 : 0);

  return finish_save(file, temp_path, path);
}

static void write_field(FILE *file, const Field *field)
{
  switch (field->type)
  {
  case TYPE_INTEGER:
    fprintf(file, "I|%d\n", field->value.integer_value);
    break;
  case TYPE_FLOAT:
    fprintf(file, "F|%.9g\n", field->value.float_value);
    break;
  case TYPE_CHARACTER:
    fprintf(file, "C|%c\n", field->value.character_value);
    break;
  case TYPE_STRING:
    fprintf(file, "S|%s\n", field->value.string_value);
    break;
  case TYPE_BOOLEAN:
    fprintf(file, "B|%d\n", field->value.boolean_value ? 1 : 0);
    break;
  }
}

static int save_records(const Database *database, const Table *table)
{
  char path[PATH_LENGTH], temp_path[PATH_LENGTH];
  const Record *record;
  size_t i;
  FILE *file;

  make_path(path, database->name, table->name, "data");
  snprintf(temp_path, PATH_LENGTH, "%s.tmp", path);
  file = fopen(temp_path, "w");
  if (file == NULL)
    return 0;

  fprintf(file, "RECORD_COUNT|%zu\n", table->record_count);
  for (record = table->first_record; record != NULL; record = record->next)
  {
    fprintf(file, "RECORD|%u\n", record->id);
    for (i = 0; i < table->column_count; i++)
      write_field(file, record->fields + i);
    fprintf(file, "END\n");
  }

  return finish_save(file, temp_path, path);
}

static int write_binary_field(FILE *file, const Field *field)
{
  size_t length;

  switch (field->type)
  {
  case TYPE_INTEGER:
    return fwrite(&field->value.integer_value, sizeof(int), 1, file) == 1;
  case TYPE_FLOAT:
    return fwrite(&field->value.float_value, sizeof(float), 1, file) == 1;
  case TYPE_CHARACTER:
    return fwrite(&field->value.character_value, sizeof(char), 1, file) == 1;
  case TYPE_BOOLEAN:
    return fwrite(&field->value.boolean_value, sizeof(bool), 1, file) == 1;
  case TYPE_STRING:
    length = strlen(field->value.string_value);
    return fwrite(&length, sizeof(size_t), 1, file) == 1 &&
           fwrite(field->value.string_value, sizeof(char), length, file) == length;
  }
  return 0;
}

static int save_binary_records(const Database *database, const Table *table)
{
  char path[PATH_LENGTH], temp_path[PATH_LENGTH];
  const char magic[4] = {'C', 'D', 'B', '1'};
  const Record *record;
  size_t i;
  FILE *file;

  make_path(path, database->name, table->name, "dat");
  snprintf(temp_path, PATH_LENGTH, "%s.tmp", path);
  file = fopen(temp_path, "wb");
  if (file == NULL)
    return 0;

  if (fwrite(magic, sizeof(char), 4, file) != 4 ||
      fwrite(&table->record_count, sizeof(size_t), 1, file) != 1) {
    fclose(file);
    remove(temp_path);
    return 0;
  }

  for (record = table->first_record; record != NULL; record = record->next)
  {
    if (fwrite(&record->id, sizeof(unsigned int), 1, file) != 1)
    {
      fclose(file);
      remove(temp_path);
      return 0;
    }
    for (i = 0; i < table->column_count; i++)
    {
      if (!write_binary_field(file, record->fields + i))
      {
        fclose(file);
        remove(temp_path);
        return 0;
      }
    }
  }

  return finish_save(file, temp_path, path);
}

int save_database(const Database *database)
{
  char path[PATH_LENGTH], temp_path[PATH_LENGTH];
  size_t i;
  FILE *file;

  if (database == NULL || database->name[0] == '\0')
    return 0;

  mkdir(DEFAULT_DATA_DIRECTORY, 0755);
  DEBUG_PRINT("Saving database: %s", database->name);
  for (i = 0; i < database->table_count; i++)
  {
    if (!save_schema(database, database->tables + i) || !save_records(database, database->tables + i) || !save_binary_records(database, database->tables + i))
      return 0;
  }

  make_path(path, database->name, NULL, "meta");
  snprintf(temp_path, PATH_LENGTH, "%s.tmp", path);
  file = fopen(temp_path, "w");
  if (file == NULL)
    return 0;

  fprintf(file, "DATABASE|%s\n", database->name);
  fprintf(file, "CREATED|%s\n", database->created_at);
  fprintf(file, "UPDATED|%s\n", database->updated_at);
  fprintf(file, "TABLE_COUNT|%zu\n", database->table_count);
  for (i = 0; i < database->table_count; i++)
    fprintf(file, "TABLE|%s\n", database->tables[i].name);

  if (!finish_save(file, temp_path, path))
    return 0;

  printf("Database saved.\n");
  log_event(LOG_INFO, "DATABASE_SAVED", database->name);
  return 1;
}

static int load_schema(const char *db_name, Table *table)
{
  char path[PATH_LENGTH];
  char type_text[20];
  int required;
  size_t i;
  FILE *file;

  make_path(path, db_name, table->name, "schema");
  file = fopen(path, "r");
  if (file == NULL)
    return 0;

  if (fscanf(file, "TABLE|%49[^\n]\n", table->name) != 1 ||
      fscanf(file, "COLUMN_COUNT|%zu\n", &table->column_count) != 1 ||
      fscanf(file, "NEXT_ID|%u\n", &table->next_record_id) != 1) {
    fclose(file);
    return 0;
  }

  table->columns = calloc(table->column_count, sizeof(Column));
  if (table->columns == NULL)
  {
    fclose(file);
    return 0;
  }

  for (i = 0; i < table->column_count; i++)
  {
    if (fscanf(file, "%49[^|]|%19[^|]|%d\n", table->columns[i].name, type_text, &required) != 3 || !parse_type_name(type_text, &table->columns[i].type))
    {
      fclose(file);
      return 0;
    }
    table->columns[i].required = required != 0;
  }

  fclose(file);
  return 1;
}

static int read_field(FILE *file, Field *field, DataType expected_type)
{
  char line[512];
  char *value;

  if (fgets(line, sizeof(line), file) == NULL)
    return 0;
  line[strcspn(line, "\n")] = '\0';
  value = strchr(line, '|');
  if (value == NULL)
    return 0;
  value++;
  field->type = expected_type;

  switch (expected_type)
  {
  case TYPE_INTEGER:
    field->value.integer_value = (int)strtol(value, NULL, 10);
    break;
  case TYPE_FLOAT:
    field->value.float_value = strtof(value, NULL);
    break;
  case TYPE_CHARACTER:
    field->value.character_value = value[0];
    break;
  case TYPE_STRING:
    field->value.string_value = malloc(strlen(value) + 1);
    if (field->value.string_value == NULL)
      return 0;
    strcpy(field->value.string_value, value);
    break;
  case TYPE_BOOLEAN:
    field->value.boolean_value = atoi(value) != 0;
    break;
  }
  return 1;
}

static int load_records(const char *db_name, Table *table)
{
  char path[PATH_LENGTH], line[512];
  long file_size;
  size_t count, i, r;
  Record *record;
  FILE *file;

  make_path(path, db_name, table->name, "data");
  file = fopen(path, "r");
  if (file == NULL)
    return 0;

  fseek(file, 0, SEEK_END);
  file_size = ftell(file);
  fseek(file, 0, SEEK_SET);
  if (file_size <= 0 || fscanf(file, "RECORD_COUNT|%zu\n", &count) != 1)
  {
    fclose(file);
    return 0;
  }

  for (r = 0; r < count; r++)
  {
    record = calloc(1, sizeof(Record));
    if (record == NULL || fscanf(file, "RECORD|%u\n", &record->id) != 1)
    {
      free(record);
      fclose(file);
      return 0;
    }
    record->fields = calloc(table->column_count, sizeof(Field));
    if (record->fields == NULL)
    {
      free(record);
      fclose(file);
      return 0;
    }
    for (i = 0; i < table->column_count; i++)
    {
      if (!read_field(file, record->fields + i, table->columns[i].type))
      {
        fclose(file);
        return 0;
      }
    }
    if (fgets(line, sizeof(line), file) == NULL || strncmp(line, "END", 3) != 0)
    {
      fclose(file);
      return 0;
    }
    record->previous = table->last_record;
    if (table->last_record == NULL)
      table->first_record = record;
    else
      table->last_record->next = record;
    table->last_record = record;
    table->record_count++;
  }

  fclose(file);
  return 1;
}

static int read_binary_field(FILE *file, Field *field, DataType type)
{
  size_t length;

  field->type = type;
  switch (type)
  {
  case TYPE_INTEGER:
    return fread(&field->value.integer_value, sizeof(int), 1, file) == 1;
  case TYPE_FLOAT:
    return fread(&field->value.float_value, sizeof(float), 1, file) == 1;
  case TYPE_CHARACTER:
    return fread(&field->value.character_value, sizeof(char), 1, file) == 1;
  case TYPE_BOOLEAN:
    return fread(&field->value.boolean_value, sizeof(bool), 1, file) == 1;
  case TYPE_STRING:
    if (fread(&length, sizeof(size_t), 1, file) != 1 || length > 10000)
      return 0;
    field->value.string_value = malloc(length + 1);
    if (field->value.string_value == NULL)
      return 0;
    if (fread(field->value.string_value, sizeof(char), length, file) != length)
    {
      free(field->value.string_value);
      field->value.string_value = NULL;
      return 0;
    }
    field->value.string_value[length] = '\0';
    return 1;
  }
  return 0;
}

// Returns -1 when the binary file does not exist
static int load_binary_records(const char *db_name, Table *table)
{
  char path[PATH_LENGTH], magic[4];
  size_t count, r, i;
  Record *record;
  FILE *file;

  make_path(path, db_name, table->name, "dat");
  file = fopen(path, "rb");
  if (file == NULL)
    return -1;

  if (fread(magic, sizeof(char), 4, file) != 4 || memcmp(magic, "CDB1", 4) != 0 ||
      fread(&count, sizeof(size_t), 1, file) != 1) {
    fclose(file);
    return 0;
  }

  for (r = 0; r < count; r++)
  {
    record = calloc(1, sizeof(Record));
    if (record == NULL || fread(&record->id, sizeof(unsigned int), 1, file) != 1)
    {
      free(record);
      fclose(file);
      return 0;
    }
    record->fields = calloc(table->column_count, sizeof(Field));
    if (record->fields == NULL)
    {
      free(record);
      fclose(file);
      return 0;
    }
    for (i = 0; i < table->column_count; i++)
    {
      if (!read_binary_field(file, record->fields + i, table->columns[i].type))
      {
        fclose(file);
        return 0;
      }
    }
    record->previous = table->last_record;
    if (table->last_record == NULL)
      table->first_record = record;
    else
      table->last_record->next = record;
    table->last_record = record;
    table->record_count++;
  }

  fclose(file);
  return 1;
}

int load_database(Database *database, const char *name)
{
  char path[PATH_LENGTH], table_name[MAX_NAME_LENGTH];
  size_t i;
  FILE *file;

  make_path(path, name, NULL, "meta");
  file = fopen(path, "r");
  if (file == NULL)
  {
    show_error(ERROR_FILE_NOT_FOUND, path);
    return 0;
  }

  free_tables(database);
  memset(database, 0, sizeof(Database));
  if (fscanf(file, "DATABASE|%49[^\n]\n", database->name) != 1 ||
      fscanf(file, "CREATED|%19[^\n]\n", database->created_at) != 1 ||
      fscanf(file, "UPDATED|%19[^\n]\n", database->updated_at) != 1 ||
      fscanf(file, "TABLE_COUNT|%zu\n", &database->table_count) != 1) {
    fclose(file);
    memset(database, 0, sizeof(Database));
    return 0;
  }

  database->tables = calloc(database->table_count, sizeof(Table));
  if (database->table_count > 0 && database->tables == NULL)
  {
    fclose(file);
    return 0;
  }

  for (i = 0; i < database->table_count; i++)
  {
    if (fscanf(file, "TABLE|%49[^\n]\n", table_name) != 1)
    {
      fclose(file);
      return 0;
    }
    strcpy(database->tables[i].name, table_name);
  }
  fclose(file);

  for (i = 0; i < database->table_count; i++)
  {
    int binary_result;

    if (!load_schema(name, database->tables + i))
    {
      free_tables(database);
      memset(database, 0, sizeof(Database));
      show_error(ERROR_CORRUPT_FILE, name);
      return 0;
    }

    binary_result = load_binary_records(name, database->tables + i);
    if (binary_result == -1)
      binary_result = load_records(name, database->tables + i);

    if (binary_result != 1) 
    {
      free_tables(database);
      memset(database, 0, sizeof(Database));
      show_error(ERROR_CORRUPT_FILE, name);
      return 0;
    }

    if (!rebuild_index(database->tables + i)) 
    {
      free_tables(database);
      memset(database, 0, sizeof(Database));
      printf("Error: Record index could not be created.\n");
      return 0;
    }
  }

  printf("Database opened: %s\n", database->name);
  return 1;
}

int delete_database_files(const char *name)
{
  Database database = {0};
  char path[PATH_LENGTH];
  size_t i;

  if (!load_database(&database, name))
    return 0;

  for (i = 0; i < database.table_count; i++)
  {
    make_path(path, name, database.tables[i].name, "schema");
    remove(path);
    make_path(path, name, database.tables[i].name, "data");
    remove(path);
    make_path(path, name, database.tables[i].name, "dat");
    remove(path);
  }
  free_tables(&database);
  make_path(path, name, NULL, "meta");
  if (remove(path) != 0)
    return 0;
  printf("Database deleted: %s\n", name);
  return 1;
}

void list_databases(void)
{
  DIR *directory;
  struct dirent *entry;
  size_t length;
  int count = 0;

  directory = opendir(DEFAULT_DATA_DIRECTORY);
  if (directory == NULL) {
    printf("There are no saved databases.\n");
    return;
  }
  while ((entry = readdir(directory)) != NULL)
  {
    length = strlen(entry->d_name);
    if (length > 5 && strcmp(entry->d_name + length - 5, ".meta") == 0)
    {
      printf("- %.*s\n", (int)(length - 5), entry->d_name);
      count++;
    }
  }
  closedir(directory);
  if (count == 0)
    printf("There are no saved databases.\n");
}