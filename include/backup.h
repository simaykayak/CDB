#ifndef BACKUP_H
#define BACKUP_H

#include "database.h"

int create_database_backup(const Database *database);
int restore_database_backup(const char *backup_path, const char *database_name);
void list_backups(void);

#endif