#include "../include/database.h"
#include "../include/query.h"
#include "../include/table.h"
#include "test_helpers.h"

void run_query_tests(void)
{
    Database database = {0};

    create_database(&database, "test_query");
    test_create_employee_table(&database);

    test_add_employee(&database, "High Salary", "51000", "true");

    test_add_employee(&database, "Low Salary", "42500", "false");

    test_set_input(
        "employees\n"
        "salary\n"
        "ASC\n"
        "2\n"
    );

    sort_records(&database);

    test_check(database.tables[0].first_record != NULL && database.tables[0].first_record->fields[2].value.float_value == 42500.0f, "Merge Sort");

    free_tables(&database);
}