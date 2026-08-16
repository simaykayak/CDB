#include <stdio.h>
#include <string.h>

#include "../include/database.h"
#include "../include/table.h"
#include "../include/record.h"
#include "../include/query.h"
#include "../include/file_manager.h"
#include "../include/index.h"
#include "../include/logger.h"
#include "../include/backup.h"
#include "../include/utils.h"

static void database_menu(Database *database, unsigned int permissions);
static int command_mode(Database *database, int *has_database, unsigned int permissions);

static UserRole select_role(void)
{
  int choice;
  do {
    printf("Select role:\n1. Admin\n2. Editor\n3. Viewer\nEnter your choice: ");
    scanf("%d", &choice);
    if (choice < 1 || choice > 3)
      printf("Invalid role.\n");
  } while (choice < 1 || choice > 3);
  return (UserRole)choice;
}

static int allow(unsigned int permissions, Permission required)
{
  if (has_permission(permissions, required))
    return 1;
  show_error(ERROR_UNAUTHORIZED_OPERATION, NULL);
  return 0;
}

int main(void)
{
  int choice, has_database = 0;
  char database_name[MAX_NAME_LENGTH];
  char backup_path[512];
  char answer;
  Database active_database = {0};
  UserRole role;
  unsigned int permissions;

  role = select_role();
  permissions = get_role_permissions(role);
  printf("Active role: %s\n", get_role_name(role));
  log_event(LOG_INFO, "ROLE_SELECTED", get_role_name(role));

  printf("Welcome to CDB!\n");
  printf("Version: %s\n", CDB_VERSION);
  DEBUG_PRINT("Platform: %s", CDB_PLATFORM);
  DEBUG_PRINT("Debug mode is active");
  do
  {
    printf("\n--- MAIN MENU ---\n");
    printf("1. Create database\n2. Open database\n3. Delete database\n");
    printf("4. List databases\n5. List backups\n6. Restore backup\n");
    printf("7. Command mode\n8. Exit\n\nEnter your choice: ");
    scanf("%d", &choice);

    switch (choice)
    {
    case 1:
      if (!allow(permissions, PERMISSION_CREATE_TABLE)) break;
      if (has_database) {
        printf("A database is already active: %s\n", active_database.name);
        break;
      }
      printf("Enter database name: ");
      scanf("%49s", database_name);
      if (create_database(&active_database, database_name))
      {
        has_database = 1;
        printf("Database created: %s\n", active_database.name);
        log_event(LOG_INFO, "DATABASE_CREATED", active_database.name);
        database_menu(&active_database, permissions);
        save_database(&active_database);
      }
      break;
    case 2:
      printf("Enter database name: ");
      scanf("%49s", database_name);
      if (has_database) {
        free_tables(&active_database);
        memset(&active_database, 0, sizeof(Database));
        has_database = 0;
      }
      if (load_database(&active_database, database_name))
      {
        has_database = 1;
        log_event(LOG_INFO, "DATABASE_OPENED", active_database.name);
        database_menu(&active_database, permissions);
        save_database(&active_database);
      } else {
        log_event(LOG_ERROR, "DATABASE_OPEN_FAILED", database_name);
      }
      break;
    case 3:
      if (!allow(permissions, PERMISSION_DELETE)) break;
      printf("Enter database name: ");
      scanf("%49s", database_name);
      if (has_database && strcmp(active_database.name, database_name) == 0) 
      {
        free_tables(&active_database);
        memset(&active_database, 0, sizeof(Database));
        has_database = 0;
      }
      if (delete_database_files(database_name))
        log_event(LOG_INFO, "DATABASE_DELETED", database_name);
      else
        log_event(LOG_ERROR, "DATABASE_DELETE_FAILED", database_name);
      break;
    case 4:
      list_databases();
      break;
    case 5:
      list_backups();
      break;
    case 6:
      if (!allow(permissions, PERMISSION_BACKUP)) break;
      printf("Enter backup path: ");
      scanf("%511s", backup_path);
      printf("Enter database name: ");
      scanf("%49s", database_name);
      printf("Restore will overwrite saved files. Continue? (y/n): ");
      scanf(" %c", &answer);
      if (answer != 'y' && answer != 'Y')
      {
        printf("Restore cancelled.\n");
        break;
      }
      if (has_database && strcmp(active_database.name, database_name) == 0)
      {
        free_tables(&active_database);
        memset(&active_database, 0, sizeof(Database));
        has_database = 0;
      }
      restore_database_backup(backup_path, database_name);
      break;
    case 7:
      if (command_mode(&active_database, &has_database, permissions))
      {
        if (has_database)
          save_database(&active_database);
        printf("Closing CDB...\n");
        log_event(LOG_INFO, "PROGRAM_CLOSED", NULL);
        choice = 8;
      }
      break;
    case 8:
      if (has_database)
        save_database(&active_database);
      printf("Closing CDB...\n");
      log_event(LOG_INFO, "PROGRAM_CLOSED", NULL);
      break;
    default:
      printf("Invalid choice.\n");
    }
  } while (choice != 8);

  free_undo_stack();
  clear_operation_queue();
  free_tables(&active_database);
  return 0;
}

static void prepare_menu_function(void)
{
  ungetc('\n', stdin);
}

static int command_mode(Database *database, int *has_database, unsigned int permissions)
{
  char line[300];
  char *first, *second, *third;

  clear_input_buffer();
  printf("\nCommand mode. Type help to see commands.\n");

  while (1)
  {
    printf("cdb> ");
    if (read_line(line, sizeof(line)) < 0)
      continue;
    if (line[0] == '\0')
      continue;

    first = strtok(line, " ");
    second = strtok(NULL, " ");
    third = strtok(NULL, " ");

    if (strcmp(first, "help") == 0)
    {
      printf("create database NAME\nuse NAME\ncreate table NAME\n");
      printf("insert into TABLE\nlist TABLE\nfind TABLE COLUMN OP VALUE\n");
      printf("sort TABLE COLUMN asc|desc\ndelete TABLE ID\nbackup NAME\nexit\n");
    } else if (strcmp(first, "create") == 0 && second != NULL &&
               strcmp(second, "database") == 0 && third != NULL) {
      if (!allow(permissions, PERMISSION_CREATE_TABLE)) continue;
      if (*has_database)
      {
        printf("A database is already active.\n");
      } else if (create_database(database, third)) {
        *has_database = 1;
        printf("Database created: %s\n", third);
        log_event(LOG_INFO, "DATABASE_CREATED", third);
      }
    } else if (strcmp(first, "use") == 0 && second != NULL) {
      if (*has_database) {
        free_tables(database);
        memset(database, 0, sizeof(Database));
        *has_database = 0;
      }
      if (load_database(database, second))
      {
        *has_database = 1;
        log_event(LOG_INFO, "DATABASE_OPENED", second);
      }
    } else if (strcmp(first, "create") == 0 && second != NULL && strcmp(second, "table") == 0 && third != NULL) {
      if (!*has_database) printf("Open a database first.\n");
      else if (allow(permissions, PERMISSION_CREATE_TABLE)) {
        printf("Creating table %s. Enter the requested table details.\n", third);
        prepare_menu_function();
        create_table(database);
      }
    } else if (strcmp(first, "insert") == 0 && second != NULL && third != NULL && strcmp(second, "into") == 0) {
      if (!*has_database) printf("Open a database first.\n");
      else if (allow(permissions, PERMISSION_INSERT)) {
        printf("Inserting into %s. Enter the requested values.\n", third);
        prepare_menu_function();
        add_record(database);
      }
    } else if (strcmp(first, "list") == 0 && second != NULL) {
      if (!*has_database) printf("Open a database first.\n");
      else if (allow(permissions, PERMISSION_READ)) {
        prepare_menu_function();
        show_records(database);
      }
    } else if (strcmp(first, "find") == 0 && second != NULL) {
      if (!*has_database) printf("Open a database first.\n");
      else if (allow(permissions, PERMISSION_READ)) {
        prepare_menu_function();
        search_records(database);
      }
    } else if (strcmp(first, "sort") == 0 && second != NULL) {
      if (!*has_database) printf("Open a database first.\n");
      else if (allow(permissions, PERMISSION_READ)) {
        sort_records(database);
      }
    } else if (strcmp(first, "delete") == 0 && second != NULL && third != NULL) {
      if (!*has_database) printf("Open a database first.\n");
      else if (allow(permissions, PERMISSION_DELETE)) {
        prepare_menu_function();
        delete_record(database);
      }
    } else if (strcmp(first, "backup") == 0 && second != NULL) {
      if (!*has_database || strcmp(database->name, second) != 0)
        printf("This database is not active.\n");
      else if (allow(permissions, PERMISSION_BACKUP) && save_database(database))
        create_database_backup(database);
    } else if (strcmp(first, "exit") == 0) {
      return 1;
    } else {
      printf("Invalid command. Type help.\n");
    }
  }
}

static void database_menu(Database *database, unsigned int permissions)
{
  int choice;

  do
  {
    printf("\n--- DATABASE MENU ---\nActive database: %s\n\n", database->name);
    printf("1. Create table\n2. Show tables\n3. Add column\n4. Delete table\n");
    printf("5. Add record\n6. Show records\n7. Search records\n8. Sort records\n");
    printf("9. Update record\n10. Delete record\n11. Undo delete\n");
    printf("12. Save database\n13. Show database info\n");
    printf("14. Show operations queue\n15. Backup database\n");
    printf("16. BST index operations\n17. Back to main menu\n");
    printf("\nEnter your choice: ");
    scanf("%d", &choice);

    switch (choice)
    {
    case 1:
      if (!allow(permissions, PERMISSION_CREATE_TABLE)) break;
      create_table(database);
      break;
    case 2:
      if (!allow(permissions, PERMISSION_READ)) break;
      show_tables(database);
      break;
    case 3:
      if (!allow(permissions, PERMISSION_CREATE_TABLE)) break;
      add_column(database);
      break;
    case 4:
      if (!allow(permissions, PERMISSION_DROP_TABLE)) break;
      delete_table(database);
      break;
    case 5:
      if (!allow(permissions, PERMISSION_INSERT)) break;
      add_record(database);
      break;
    case 6:
      if (!allow(permissions, PERMISSION_READ)) break;
      show_records(database);
      break;
    case 7:
      if (!allow(permissions, PERMISSION_READ)) break;
      search_records(database);
      break;
    case 8:
      if (!allow(permissions, PERMISSION_READ)) break;
      sort_records(database);
      break;
    case 9:
      if (!allow(permissions, PERMISSION_UPDATE)) break;
      update_record(database);
      break;
    case 10:
      if (!allow(permissions, PERMISSION_DELETE)) break;
      delete_record(database);
      break;
    case 11:
      if (!allow(permissions, PERMISSION_DELETE)) break;
      undo_last_delete(database);
      break;
    case 12:
      save_database(database);
      break;
    case 13:
      if (!allow(permissions, PERMISSION_READ)) break;
      show_database(database);
      break;
    case 14:
      if (!allow(permissions, PERMISSION_READ)) break;
      show_operation_queue();
      break;
    case 15:
      if (!allow(permissions, PERMISSION_BACKUP)) break;
      if (save_database(database))
        create_database_backup(database);
      break;
    case 16:
      if (!allow(permissions, PERMISSION_READ)) break;
      bst_index_menu(database);
      break;
    case 17:
      printf("Going back to main menu...\n");
      break;
    default:
      printf("Invalid choice.\n");
    }
  } while (choice != 17);
}