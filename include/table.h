#ifndef TABLE_H
#define TABLE_H

#include "database.h"

int create_table(Database *database);
int add_column(Database *database);
int delete_table(Database *database);

void show_tables(const Database *database);
void free_tables(Database *database);

#endif