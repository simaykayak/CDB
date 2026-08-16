#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#define CDB_VERSION "1.0.0"
#define DEFAULT_DATA_DIRECTORY "data"
#define DEFAULT_LOG_DIRECTORY "logs"
#define DEFAULT_BACKUP_DIRECTORY "backups"

#ifdef _WIN32
#define PATH_SEPARATOR "\\"
#define CDB_PLATFORM "Windows"
#elif defined(__APPLE__)
#define PATH_SEPARATOR "/"
#define CDB_PLATFORM "macOS"
#else
#define PATH_SEPARATOR "/"
#define CDB_PLATFORM "Linux"
#endif

#ifdef DEBUG
#define DEBUG_PRINT(...)                 \
    do                                   \
    {                                    \
        printf("[DEBUG] ");              \
        printf(__VA_ARGS__);             \
        printf("\n");                    \
    } while (0)
#else
#define DEBUG_PRINT(...) do { } while (0)
#endif

typedef enum
{
    ERROR_FILE_NOT_FOUND,
    ERROR_MEMORY_ALLOCATION,
    ERROR_TABLE_NOT_FOUND,
    ERROR_RECORD_NOT_FOUND,
    ERROR_INVALID_DATA_TYPE,
    ERROR_DUPLICATE_TABLE,
    ERROR_DUPLICATE_RECORD_ID,
    ERROR_CORRUPT_FILE,
    ERROR_UNAUTHORIZED_OPERATION
} ErrorCode;

typedef enum
{
    PERMISSION_READ = 1u << 0,
    PERMISSION_INSERT = 1u << 1,
    PERMISSION_UPDATE = 1u << 2,
    PERMISSION_DELETE = 1u << 3,
    PERMISSION_CREATE_TABLE = 1u << 4,
    PERMISSION_DROP_TABLE = 1u << 5,
    PERMISSION_BACKUP = 1u << 6
} Permission;

typedef enum
{
    ROLE_ADMIN = 1,
    ROLE_EDITOR,
    ROLE_VIEWER
} UserRole;

void clear_input_buffer(void);
int read_line(char *text, size_t size);
int parse_integer(const char *text, int *value);
int parse_float(const char *text, float *value);
int parse_boolean(const char *text, bool *value);
void show_error(ErrorCode code, const char *detail);
unsigned int get_role_permissions(UserRole role);
int has_permission(unsigned int permissions, Permission permission);
const char *get_role_name(UserRole role);

#endif