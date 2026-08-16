#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

#include "../include/database.h"

void test_check(int condition, const char *name);
int test_set_input(const char *text);

int test_create_employee_table(Database *database);

int test_add_employee(Database *database, const char *name, const char *salary, const char *active);

int test_passed_count(void);
int test_failed_count(void);

#endif