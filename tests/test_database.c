#include "../include/database.h"
#include "../include/table.h"
#include "test_helpers.h"

void run_database_tests(void)
{
    Database database = {0};

    test_check(create_database(&database, "test_database") == 1, "Database creation");

    test_check(database.table_count == 0 && database.tables == NULL, "New database is empty");

    free_tables(&database);
}