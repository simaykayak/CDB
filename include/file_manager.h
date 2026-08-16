#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include "database.h"

int save_database(const Database *database);
int load_database(Database *database, const char *name);
int delete_database_files(const char *name);
void list_databases(void);

#endif