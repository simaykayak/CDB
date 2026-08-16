#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "../include/backup.h"
#include "../include/logger.h"
#include "../include/utils.h"

#define BACKUP_PATH_LENGTH 512
#define COPY_BUFFER_SIZE 4096

static int copy_file(const char *source_path, const char *destination_path)
{
    unsigned char buffer[COPY_BUFFER_SIZE];
    size_t byte_count;
    FILE *source;
    FILE *destination;

    source = fopen(source_path, "rb");
    if (source == NULL)
    {
        return 0;
    }

    destination = fopen(destination_path, "wb");
    if (destination == NULL)
    {
        fclose(source);
        return 0;
    }

    while ((byte_count = fread(buffer, 1, sizeof(buffer), source)) > 0)
    {
        if (fwrite(buffer, 1, byte_count, destination) != byte_count)
        {
            fclose(source);
            fclose(destination);
            return 0;
        }
    }

    if (ferror(source))
    {
        fclose(source);
        fclose(destination);
        return 0;
    }

    if (fclose(source) != 0 || fclose(destination) != 0)
    {
        return 0;
    }

    return 1;
}

static int belongs_to_database(const char *file_name, const char *database_name)
{
    size_t name_length;

    name_length = strlen(database_name);
    return strncmp(file_name, database_name, name_length) == 0 &&
           (file_name[name_length] == '.' || file_name[name_length] == '_');
}

int create_database_backup(const Database *database)
{
    char date[20];
    char backup_path[BACKUP_PATH_LENGTH];
    char source_path[BACKUP_PATH_LENGTH];
    char destination_path[BACKUP_PATH_LENGTH];
    time_t current_time;
    struct tm *time_information;
    DIR *directory;
    struct dirent *entry;
    int copied_file_count;

    if (database == NULL || database->name[0] == '\0')
    {
        return 0;
    }

    current_time = time(NULL);
    time_information = localtime(&current_time);
    if (time_information == NULL)
    {
        return 0;
    }

    strftime(date, sizeof(date), "%Y_%m_%d_%H_%M_%S", time_information);
    mkdir(DEFAULT_BACKUP_DIRECTORY, 0755);
    snprintf(backup_path, sizeof(backup_path), DEFAULT_BACKUP_DIRECTORY PATH_SEPARATOR "%s_%s", database->name, date);

    if (mkdir(backup_path, 0755) != 0)
    {
        printf("Error: Backup folder could not be created.\n");
        log_event(LOG_ERROR, "BACKUP_FOLDER_FAILED", database->name);
        return 0;
    }

    directory = opendir(DEFAULT_DATA_DIRECTORY);
    if (directory == NULL)
    {
        show_error(ERROR_FILE_NOT_FOUND, "data");
        return 0;
    }

    copied_file_count = 0;
    while ((entry = readdir(directory)) != NULL)
    {
        if (!belongs_to_database(entry->d_name, database->name))
        {
            continue;
        }

        snprintf(source_path, sizeof(source_path), DEFAULT_DATA_DIRECTORY PATH_SEPARATOR "%s", entry->d_name);
        snprintf(destination_path, sizeof(destination_path), "%s/%s", backup_path, entry->d_name);

        if (!copy_file(source_path, destination_path))
        {
            closedir(directory);
            show_error(ERROR_FILE_NOT_FOUND, source_path);
            return 0;
        }

        copied_file_count++;
    }
    closedir(directory);

    snprintf(destination_path, sizeof(destination_path), "%s/cdb.log", backup_path);
    copy_file(DEFAULT_LOG_DIRECTORY PATH_SEPARATOR "cdb.log", destination_path);

    if (copied_file_count == 0)
    {
        show_error(ERROR_FILE_NOT_FOUND, database->name);
        return 0;
    }

    printf("Backup created: %s\n", backup_path);
    log_event(LOG_INFO, "BACKUP_CREATED", backup_path);
    return 1;
}

int restore_database_backup(const char *backup_path, const char *database_name)
{
    char source_path[BACKUP_PATH_LENGTH];
    char destination_path[BACKUP_PATH_LENGTH];
    DIR *directory;
    struct dirent *entry;
    int copied_file_count;

    if (backup_path == NULL || database_name == NULL)
    {
        return 0;
    }

    directory = opendir(backup_path);
    if (directory == NULL)
    {
        show_error(ERROR_FILE_NOT_FOUND, backup_path);
        return 0;
    }

    mkdir(DEFAULT_DATA_DIRECTORY, 0755);
    mkdir(DEFAULT_LOG_DIRECTORY, 0755);
    copied_file_count = 0;

    while ((entry = readdir(directory)) != NULL)
    {
        snprintf(source_path, sizeof(source_path), "%s/%s", backup_path, entry->d_name);

        if (belongs_to_database(entry->d_name, database_name))
        {
            snprintf(destination_path, sizeof(destination_path), DEFAULT_DATA_DIRECTORY PATH_SEPARATOR "%s", entry->d_name);
        }
        else if (strcmp(entry->d_name, "cdb.log") == 0)
        {
            snprintf(destination_path, sizeof(destination_path), DEFAULT_LOG_DIRECTORY PATH_SEPARATOR "cdb.log");
        }
        else
        {
            continue;
        }

        if (!copy_file(source_path, destination_path))
        {
            closedir(directory);
            show_error(ERROR_FILE_NOT_FOUND, source_path);
            return 0;
        }

        copied_file_count++;
    }
    closedir(directory);

    if (copied_file_count == 0)
    {
        show_error(ERROR_CORRUPT_FILE, backup_path);
        return 0;
    }

    printf("Backup restored: %s\n", database_name);
    log_event(LOG_INFO, "BACKUP_RESTORED", database_name);
    return 1;
}

void list_backups(void)
{
    DIR *directory;
    struct dirent *entry;
    int count;

    directory = opendir(DEFAULT_BACKUP_DIRECTORY);
    if (directory == NULL)
    {
        printf("There are no backups.\n");
        return;
    }

    printf("\n--- BACKUPS ---\n");
    count = 0;
    while ((entry = readdir(directory)) != NULL)
    {
        if (entry->d_name[0] != '.')
        {
            printf("- %s%s%s\n", DEFAULT_BACKUP_DIRECTORY, PATH_SEPARATOR, entry->d_name);
            count++;
        }
    }
    closedir(directory);

    if (count == 0)
    {
        printf("There are no backups.\n");
    }
}