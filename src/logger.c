#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "../include/logger.h"
#include "../include/utils.h"

typedef struct OperationNode
{
    OperationType type;
    char table_name[MAX_NAME_LENGTH];
    unsigned int record_id;
    struct OperationNode *next;
} OperationNode;

static OperationNode *queue_front = NULL;
static OperationNode *queue_rear = NULL;

static const char *log_level_name(LogLevel level)
{
    switch (level)
    {
        case LOG_INFO:
            return "INFO";
        case LOG_WARNING:
            return "WARNING";
        case LOG_ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

static FILE *open_log_file(void)
{
    mkdir(DEFAULT_LOG_DIRECTORY, 0755);
    return fopen(DEFAULT_LOG_DIRECTORY PATH_SEPARATOR "cdb.log", "a");
}

static void write_log_start(FILE *file, LogLevel level)
{
    char date[20];
    time_t current_time;
    struct tm *time_information;

    current_time = time(NULL);
    time_information = localtime(&current_time);

    if (time_information == NULL)
    {
        strcpy(date, "Unknown time");
    }
    else
    {
        strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", time_information);
    }

    fprintf(file, "[%s] [%s] ", date, log_level_name(level));
}

int log_event(LogLevel level, const char *event, const char *name)
{
    FILE *file;

    if (event == NULL)
    {
        return 0;
    }

    file = open_log_file();
    if (file == NULL)
    {
        return 0;
    }

    write_log_start(file, level);
    fprintf(file, "%s", event);
    if (name != NULL && name[0] != '\0')
    {
        fprintf(file, " %s", name);
    }
    fprintf(file, "\n");

    return fclose(file) == 0;
}

int log_record_event(LogLevel level, const char *event, const char *table_name, unsigned int record_id)
{
    FILE *file;

    if (event == NULL || table_name == NULL)
    {
        return 0;
    }

    file = open_log_file();
    if (file == NULL)
    {
        return 0;
    }

    write_log_start(file, level);
    fprintf(file, "%s %s ID=%u\n", event, table_name, record_id);

    return fclose(file) == 0;
}

static const char *operation_name(OperationType type)
{
    switch (type)
    {
        case OPERATION_ADD:
            return "ADD";
        case OPERATION_UPDATE:
            return "UPDATE";
        case OPERATION_DELETE:
            return "DELETE";
        default:
            return "UNKNOWN";
    }
}

int enqueue_operation(OperationType type, const char *table_name, unsigned int record_id)
{
    OperationNode *new_node;

    if (table_name == NULL)
    {
        return 0;
    }

    new_node = malloc(sizeof(OperationNode));
    if (new_node == NULL)
    {
        return 0;
    }

    new_node->type = type;
    strcpy(new_node->table_name, table_name);
    new_node->record_id = record_id;
    new_node->next = NULL;

    if (queue_rear == NULL)
    {
        queue_front = new_node;
    }
    else
    {
        queue_rear->next = new_node;
    }

    queue_rear = new_node;
    return 1;
}

void show_operation_queue(void)
{
    const OperationNode *current;
    size_t position;

    if (queue_front == NULL)
    {
        printf("The operation queue is empty.\n");
        return;
    }

    printf("\n--- OPERATION QUEUE ---\n");
    current = queue_front;
    position = 1;

    while (current != NULL)
    {
        printf("%zu. %s %s %u\n", position, operation_name(current->type), current->table_name, current->record_id);
        current = current->next;
        position++;
    }
}

void clear_operation_queue(void)
{
    OperationNode *current;
    OperationNode *next;

    current = queue_front;
    while (current != NULL)
    {
        next = current->next;
        free(current);
        current = next;
    }

    queue_front = NULL;
    queue_rear = NULL;
}