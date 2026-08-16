#include <stdio.h>

#include "../include/database.h"
#include "../include/file_manager.h"
#include "../include/table.h"
#include "test_helpers.h"

void run_file_manager_tests(void)
{
    Database database = {0};
    Database loaded = {0};
    Database empty = {0};
    Database loaded_empty = {0};
    Database corrupt = {0};

    FILE *file;

    create_database(&database, "test_files");
    test_create_employee_table(&database);

    test_add_employee(&database, "Saved User", "45000", "true");

    test_check(save_database(&database) == 1, "Database save");

    test_check(load_database(&loaded, "test_files") == 1 && loaded.table_count == 1 && loaded.tables[0].record_count == 1, "Database load");

    create_database(&empty, "test_empty");
    save_database(&empty);

    test_check(load_database(&loaded_empty, "test_empty") == 1 && loaded_empty.table_count == 0, "Empty database load");

    file = fopen("data/test_corrupt.meta", "w");

    if (file != NULL)
    {
        fprintf(file, "damaged file\n");
        fclose(file);
    }

    test_check(load_database(&corrupt, "test_corrupt") == 0, "Corrupt file validation");

    free_tables(&database);
    free_tables(&loaded);
    free_tables(&empty);
    free_tables(&loaded_empty);
    free_tables(&corrupt);
}