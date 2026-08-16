#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/utils.h"
#include "../include/logger.h"

static const char *error_message(ErrorCode code)
{
  switch (code)
  {
    case ERROR_FILE_NOT_FOUND:
      return "File not found";
    case ERROR_MEMORY_ALLOCATION:
      return "Memory could not be allocated";
    case ERROR_TABLE_NOT_FOUND:
      return "Table not found";
    case ERROR_RECORD_NOT_FOUND:
      return "Record not found";
    case ERROR_INVALID_DATA_TYPE:
      return "Invalid data type";
    case ERROR_DUPLICATE_TABLE:
      return "A table with this name already exists";
    case ERROR_DUPLICATE_RECORD_ID:
      return "A record with this ID already exists";
    case ERROR_CORRUPT_FILE:
      return "Database file is damaged";
    case ERROR_UNAUTHORIZED_OPERATION:
      return "You are not allowed to perform this operation";
    default:
      return "Unknown error";
  }
}

static const char *error_log_name(ErrorCode code)
{
  switch (code)
  {
    case ERROR_FILE_NOT_FOUND:
      return "FILE_NOT_FOUND";
    case ERROR_MEMORY_ALLOCATION:
      return "MEMORY_ALLOCATION_FAILED";
    case ERROR_TABLE_NOT_FOUND:
      return "TABLE_NOT_FOUND";
    case ERROR_RECORD_NOT_FOUND:
      return "RECORD_NOT_FOUND";
    case ERROR_INVALID_DATA_TYPE:
      return "INVALID_DATA_TYPE";
    case ERROR_DUPLICATE_TABLE:
      return "DUPLICATE_TABLE";
    case ERROR_DUPLICATE_RECORD_ID:
      return "DUPLICATE_RECORD_ID";
    case ERROR_CORRUPT_FILE:
      return "CORRUPT_FILE";
    case ERROR_UNAUTHORIZED_OPERATION:
      return "UNAUTHORIZED_OPERATION";
    default:
      return "UNKNOWN_ERROR";
  }
}

void show_error(ErrorCode code, const char *detail)
{
  printf("Error: %s", error_message(code));

  if (detail != NULL && detail[0] != '\0')
  {
    printf(" (%s)", detail);
  }

  printf(".\n");
  log_event(LOG_ERROR, error_log_name(code), detail);
}

unsigned int get_role_permissions(UserRole role)
{
  unsigned int admin_permissions;
  unsigned int editor_permissions;

  admin_permissions = PERMISSION_READ |
                      PERMISSION_INSERT |
                      PERMISSION_UPDATE |
                      PERMISSION_DELETE |
                      PERMISSION_CREATE_TABLE |
                      PERMISSION_DROP_TABLE |
                      PERMISSION_BACKUP;

  // XOR removes DROP_TABLE and BACKUP from the editor role
  editor_permissions = admin_permissions ^ (PERMISSION_DROP_TABLE | PERMISSION_BACKUP);

  switch (role)
  {
    case ROLE_ADMIN:
      return admin_permissions;
    case ROLE_EDITOR:
      return editor_permissions;
    case ROLE_VIEWER:
      return PERMISSION_READ;
    default:
      return 0;
  }
}

int has_permission(unsigned int permissions, Permission permission)
{
  return (permissions & (unsigned int)permission) != 0;
}

const char *get_role_name(UserRole role)
{
  switch (role)
  {
    case ROLE_ADMIN:
      return "Admin";
    case ROLE_EDITOR:
      return "Editor";
    case ROLE_VIEWER:
      return "Viewer";
    default:
      return "Unknown";
  }
}

void clear_input_buffer(void)
{
  int character;

  while ((character = getchar()) != '\n' && character != EOF)
  {
  }
}

int read_line(char *text, size_t size)
{
  size_t length;

  if (fgets(text, size, stdin) == NULL)
  {
    return -1;
  }

  length = strlen(text);

  if (length == 0 || text[length - 1] != '\n')
  {
    clear_input_buffer();
    return -1;
  }

  text[length - 1] = '\0';
  return text[0] == '\0' ? 0 : 1;
}

int parse_integer(const char *text, int *value) 
{
  char *end;
  long number;

  if (text == NULL || value == NULL) 
  {
    return 0;
  }

  number = strtol(text, &end, 10);

  if (end == text || *end != '\0' || number < INT_MIN || number > INT_MAX) 
  {
    return 0;
  }

  *value = (int)number;
  return 1;
}

int parse_float(const char *text, float *value) 
{
  char *end;
  float number;

  if (text == NULL || value == NULL) 
  {
    return 0;
  }

  number = strtof(text, &end);

  if (end == text || *end != '\0') 
  {
    return 0;
  }

  *value = number;
  return 1;
}

int parse_boolean(const char *text, bool *value) 
{
  if (text == NULL || value == NULL) 
  {
    return 0;
  }

  if (strcmp(text, "true") == 0) 
  {
    *value = true;
    return 1;
  }

  if (strcmp(text, "false") == 0) 
  {
    *value = false;
    return 1;
  }

  if (strcmp(text, "1") == 0 || strcmp(text, "0") == 0) 
  {
    *value = atoi(text) == 1;
    return 1;
  }

  return 0;
}