#include "../include/database.h"
#include "../include/table.h"
#include "test_helpers.h"

void run_table_tests(void)
{
    Database database = {0};

    create_database(&database, "test_table");

    test_check(test_create_employee_table(&database) == 1, "Table creation");

    test_set_input("employees\n");

    test_check(create_table(&database) == 0, "Duplicate table validation");

    test_set_input(
        "employees\n"
        "department\n"
        "4\n"
    );

    test_check(add_column(&database) == 1 && database.tables[0].column_count == 5, "Dynamic column memory growth");

    free_tables(&database);
}