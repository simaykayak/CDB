#include "../include/database.h"
#include "../include/index.h"
#include "../include/logger.h"
#include "../include/record.h"
#include "../include/table.h"
#include "test_helpers.h"

void run_record_tests(void)
{
    Database database = {0};

    create_database(&database, "test_record");
    test_create_employee_table(&database);

    test_set_input(
        "\n"
        "employees\n"
        "Invalid User\n"
        "not_a_number\n"
    );

    test_check(add_record(&database) == 0 && database.tables[0].record_count == 0, "Invalid float validation");

    test_check(test_add_employee(&database, "Ahmet Test", "42500", "true") == 1, "Record insertion");

    test_set_input(
        "\n"
        "employees\n"
        "1\n"
        "y\n"
    );

    test_check(delete_record(&database) == 1 && database.tables[0].record_count == 0, "Record deletion");

    test_check(undo_last_delete(&database) == 1 && database.tables[0].record_count == 1 && find_record_by_id(&database.tables[0], 1) != NULL, "Deleted record restoration");

    free_tables(&database);
    free_undo_stack();
    clear_operation_queue();
}