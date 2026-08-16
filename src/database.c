#include <stdio.h>
#include <string.h>
#include <time.h>

#include "../include/database.h"

int create_database(Database *database, const char *name)
{
    time_t current_time;
    struct tm *time_information;

    if (database == NULL || name == NULL)
    {
        return 0;
    }

    if (name[0] == '\0')
    {
        printf("Error: Database name cannot be empty.\n");
        return 0;
    }

    if (strlen(name) >= MAX_NAME_LENGTH)
    {
        printf("Error: Database name is too long.\n");
        return 0;
    }

    strcpy(database->name, name);

    database->tables = NULL;
    database->table_count = 0;

    current_time = time(NULL);
    time_information = localtime(&current_time);

    if (time_information != NULL)
    {
        strftime(database->created_at, DATE_LENGTH, "%Y-%m-%d %H:%M", time_information);

        strcpy(database->updated_at, database->created_at);
    }
    else
    {
        strcpy(database->created_at, "Unknown");
        strcpy(database->updated_at, "Unknown");
    }

    return 1;
}

void update_database_time(Database *database)
{
    time_t current_time;
    struct tm *time_information;

    if (database == NULL)
    {
        return;
    }

    current_time = time(NULL);
    time_information = localtime(&current_time);

    if (time_information != NULL)
    {
        strftime(database->updated_at, DATE_LENGTH, "%Y-%m-%d %H:%M:%S", time_information);
    }
}

void show_database(const Database *database)
{
    if (database == NULL || database->name[0] == '\0')
    {
        printf("There is no active database.\n");
        return;
    }

    printf("\n--- DATABASE INFO ---\n");
    printf("Name: %s\n", database->name);
    printf("Created at: %s\n", database->created_at);
    printf("Updated at: %s\n", database->updated_at);
    printf("Table count: %zu\n", database->table_count);
}