#include <stdio.h>

#include "test_helpers.h"

void run_database_tests(void);
void run_table_tests(void);
void run_record_tests(void);
void run_query_tests(void);
void run_file_manager_tests(void);
void run_index_tests(void);
void run_utils_tests(void);

int main(void)
{
    run_database_tests();
    run_table_tests();
    run_record_tests();
    run_query_tests();
    run_file_manager_tests();
    run_index_tests();
    run_utils_tests();

    printf("\nResult: %d passed, %d failed\n", test_passed_count(), test_failed_count());

    if (test_failed_count() == 0)
    {
        return 0;
    }

    return 1;
}