#ifndef RECORD_H
#define RECORD_H

#include "database.h"

int add_record(Database *database);
int update_record(Database *database);
int delete_record(Database *database);
int undo_last_delete(Database *database);

void show_records(const Database *database);
void free_records(Table *table);
void free_undo_stack(void);

#endif