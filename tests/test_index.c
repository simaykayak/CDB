#include "../include/database.h"
#include "../include/index.h"
#include "test_helpers.h"

void run_index_tests(void)
{
    Table table = {0};
    Record first_record = {0};
    Record second_record = {0};

    first_record.id = 1;
    second_record.id = 102;

    test_check
    (
        create_index(&table) == 1 &&

        add_record_to_index(
            &table,
            &first_record
        ) == 1 &&

        add_record_to_index(
            &table,
            &second_record
        ) == 1 &&

        find_record_by_id(
            &table,
            1
        ) == &first_record &&

        find_record_by_id(
            &table,
            102
        ) == &second_record,

        "Hash collision with separate chaining"
    );

    free_index(&table);
}