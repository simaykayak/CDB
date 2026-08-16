#ifndef LOGGER_H
#define LOGGER_H

#include "database.h"

typedef enum
{
    OPERATION_ADD,
    OPERATION_UPDATE,
    OPERATION_DELETE
} OperationType;

typedef enum
{
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR
} LogLevel;

int enqueue_operation(OperationType type, const char *table_name, unsigned int record_id);
void show_operation_queue(void);
void clear_operation_queue(void);

int log_event(LogLevel level, const char *event, const char *name);
int log_record_event(LogLevel level, const char *event, const char *table_name, unsigned int record_id);

#endif