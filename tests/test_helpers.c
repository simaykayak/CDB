#include <stdio.h>

#include "../include/record.h"
#include "../include/table.h"
#include "test_helpers.h"

static int passed = 0;
static int failed = 0;

void test_check(int condition, const char *name)
{
    if (condition)
    {
        printf("[PASS] %s\n", name);
        passed++;
    }
    else
    {
        printf("[FAIL] %s\n", name);
        failed++;
    }
}

int test_set_input(const char *text)
{
    FILE *file;

    file = fopen("tests/test_input.txt", "w");

    if (file == NULL)
    {
        return 0;
    }

    fprintf(file, "%s", text);
    fclose(file);

    return freopen("tests/test_input.txt", "r", stdin) != NULL;
}

int test_create_employee_table(Database *database)
{
    int input_ready;

    input_ready = test_set_input(
        "employees\n"
        "4\n"
        "id\n"
        "1\n"
        "name\n"
        "4\n"
        "salary\n"
        "2\n"
        "active\n"
        "5\n"
    );

    if (!input_ready)
    {
        return 0;
    }

    return create_table(database);
}

int test_add_employee(Database *database, const char *name, const char *salary, const char *active)
{
    char input[300];

    snprintf(input, sizeof(input), "\nemployees\n%s\n%s\n%s\n2\n", name, salary, active);

    if (!test_set_input(input))
    {
        return 0;
    }

    return add_record(database);
}

int test_passed_count(void)
{
    return passed;
}

int test_failed_count(void)
{
    return failed;
}