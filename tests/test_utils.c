#include <stdbool.h>

#include "../include/utils.h"
#include "test_helpers.h"

void run_utils_tests(void)
{
    unsigned int viewer_permissions;

    int integer_value;
    float float_value;
    bool boolean_value;

    viewer_permissions = get_role_permissions(ROLE_VIEWER);

    test_check
    (
        has_permission(
            viewer_permissions,
            PERMISSION_READ
        ) &&

        !has_permission(
            viewer_permissions,
            PERMISSION_DELETE
        ),

        "Unauthorized delete protection"
    );

    test_check
    (
        parse_integer(
            "25",
            &integer_value
        ) &&
        integer_value == 25,

        "Integer conversion"
    );

    test_check
    (
        parse_float(
            "42.5",
            &float_value
        ) &&
        float_value == 42.5f,

        "Float conversion"
    );

    test_check
    (
        parse_boolean(
            "true",
            &boolean_value
        ) &&
        boolean_value,

        "Boolean conversion"
    );
}