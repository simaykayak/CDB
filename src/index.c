#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/index.h"
#include "../include/logger.h"
#include "../include/utils.h"

static size_t hash_id(const HashIndex *index, unsigned int id)
{
    return id % index->bucket_count;
}

int create_index(Table *table)
{
    HashIndex *index;

    if (table == NULL)
    {
        return 0;
    }

    if (table->index != NULL)
    {
        return 1;
    }

    index = calloc(1, sizeof(HashIndex));
    if (index == NULL)
    {
        return 0;
    }

    index->bucket_count = INDEX_BUCKET_COUNT;
    index->buckets = calloc(index->bucket_count, sizeof(IndexNode *));
    if (index->buckets == NULL)
    {
        free(index);
        return 0;
    }

    table->index = index;
    return 1;
}

int add_record_to_index(Table *table, Record *record)
{
    size_t bucket;
    IndexNode *node;

    if (table == NULL || record == NULL)
    {
        return 0;
    }

    if (!create_index(table))
    {
        return 0;
    }

    if (find_record_by_id(table, record->id) != NULL)
    {
        return 0;
    }

    node = malloc(sizeof(IndexNode));
    if (node == NULL)
    {
        return 0;
    }

    bucket = hash_id(table->index, record->id);
    node->id = record->id;
    node->record = record;
    node->next = table->index->buckets[bucket];
    table->index->buckets[bucket] = node;
    return 1;
}

Record *find_record_by_id(const Table *table, unsigned int id)
{
    size_t bucket;
    IndexNode *node;

    if (table == NULL || table->index == NULL)
    {
        return NULL;
    }

    bucket = hash_id(table->index, id);
    node = table->index->buckets[bucket];

    while (node != NULL)
    {
        if (node->id == id)
        {
            return node->record;
        }

        node = node->next;
    }

    return NULL;
}

void remove_record_from_index(Table *table, unsigned int id)
{
    size_t bucket;
    IndexNode *node;
    IndexNode *previous;

    if (table == NULL || table->index == NULL)
    {
        return;
    }

    bucket = hash_id(table->index, id);
    node = table->index->buckets[bucket];
    previous = NULL;

    while (node != NULL)
    {
        if (node->id == id)
        {
            if (previous == NULL)
            {
                table->index->buckets[bucket] = node->next;
            }
            else
            {
                previous->next = node->next;
            }

            free(node);
            return;
        }

        previous = node;
        node = node->next;
    }
}

void free_index(Table *table)
{
    size_t i;
    IndexNode *node;
    IndexNode *next;

    if (table == NULL || table->index == NULL)
    {
        return;
    }

    for (i = 0; i < table->index->bucket_count; i++)
    {
        node = table->index->buckets[i];

        while (node != NULL)
        {
            next = node->next;
            free(node);
            node = next;
        }
    }

    free(table->index->buckets);
    free(table->index);
    table->index = NULL;
}

int rebuild_index(Table *table)
{
    Record *record;

    if (table == NULL)
    {
        return 0;
    }

    free_index(table);
    if (!create_index(table))
    {
        return 0;
    }

    record = table->first_record;
    while (record != NULL)
    {
        if (!add_record_to_index(table, record))
        {
            free_index(table);
            return 0;
        }

        record = record->next;
    }

    return 1;
}

static Table *find_table_for_bst(Database *database, const char *name)
{
    size_t i;

    for (i = 0; i < database->table_count; i++)
    {
        if (strcmp(database->tables[i].name, name) == 0)
        {
            return database->tables + i;
        }
    }

    return NULL;
}

static int find_numeric_column(const Table *table, const char *name)
{
    size_t i;

    for (i = 0; i < table->column_count; i++)
    {
        if (strcmp(table->columns[i].name, name) == 0 &&
            (table->columns[i].type == TYPE_INTEGER ||
             table->columns[i].type == TYPE_FLOAT))
        {
            return (int)i;
        }
    }

    return -1;
}

static float numeric_key(const Field *field, DataType type)
{
    if (type == TYPE_INTEGER)
    {
        return (float)field->value.integer_value;
    }

    return field->value.float_value;
}

static BSTNode *insert_bst_node(BSTNode *root, float key, Record *record, int *success)
{
    BSTNode *new_node;

    if (root == NULL)
    {
        new_node = malloc(sizeof(BSTNode));
        if (new_node == NULL)
        {
            *success = 0;
            return NULL;
        }

        new_node->key = key;
        new_node->record = record;
        new_node->left = NULL;
        new_node->right = NULL;
        return new_node;
    }

    if (key < root->key)
    {
        root->left = insert_bst_node(root->left, key, record, success);
    }
    else
    {
        root->right = insert_bst_node(root->right, key, record, success);
    }

    return root;
}

static void free_bst(BSTNode *root)
{
    if (root == NULL)
    {
        return;
    }

    free_bst(root->left);
    free_bst(root->right);
    free(root);
}

static void print_bst_node(const BSTNode *node)
{
    printf("ID=%u | value=%.2f\n", node->record->id, node->key);
}

static void inorder_bst(const BSTNode *root)
{
    if (root == NULL) return;
    inorder_bst(root->left);
    print_bst_node(root);
    inorder_bst(root->right);
}

static void preorder_bst(const BSTNode *root)
{
    if (root == NULL) return;
    print_bst_node(root);
    preorder_bst(root->left);
    preorder_bst(root->right);
}

static void postorder_bst(const BSTNode *root)
{
    if (root == NULL) return;
    postorder_bst(root->left);
    postorder_bst(root->right);
    print_bst_node(root);
}

static int find_exact_bst(const BSTNode *root, float key)
{
    int found;

    if (root == NULL) return 0;
    if (key < root->key) return find_exact_bst(root->left, key);
    if (key > root->key) return find_exact_bst(root->right, key);

    print_bst_node(root);
    found = 1;
    if (find_exact_bst(root->right, key)) found = 1;
    return found;
}

static void range_bst(const BSTNode *root, float minimum, float maximum)
{
    if (root == NULL) return;
    if (root->key > minimum) range_bst(root->left, minimum, maximum);
    if (root->key >= minimum && root->key <= maximum) print_bst_node(root);
    if (root->key < maximum) range_bst(root->right, minimum, maximum);
}

static const BSTNode *minimum_bst(const BSTNode *root)
{
    if (root == NULL || root->left == NULL) return root;
    return minimum_bst(root->left);
}

static const BSTNode *maximum_bst(const BSTNode *root)
{
    if (root == NULL || root->right == NULL) return root;
    return maximum_bst(root->right);
}

static BSTNode *build_bst(Table *table, size_t column_index)
{
    BSTNode *root;
    Record *record;
    float key;
    int success;

    root = NULL;
    success = 1;
    record = table->first_record;

    while (record != NULL)
    {
        key = numeric_key(record->fields + column_index,
                          table->columns[column_index].type);
        root = insert_bst_node(root, key, record, &success);
        if (!success)
        {
            free_bst(root);
            return NULL;
        }
        record = record->next;
    }

    return root;
}

void bst_index_menu(Database *database)
{
    char table_name[MAX_NAME_LENGTH];
    char column_name[MAX_NAME_LENGTH];
    Table *table;
    BSTNode *root;
    const BSTNode *result;
    int column_index;
    int choice;
    float value, minimum, maximum;

    if (database == NULL || database->table_count == 0)
    {
        printf("There are no tables.\n");
        return;
    }

    printf("Enter table name: ");
    scanf("%49s", table_name);
    table = find_table_for_bst(database, table_name);
    if (table == NULL)
    {
        show_error(ERROR_TABLE_NOT_FOUND, table_name);
        return;
    }

    printf("Enter numeric column name: ");
    scanf("%49s", column_name);
    column_index = find_numeric_column(table, column_name);
    if (column_index < 0)
    {
        printf("Error: Column must be INTEGER or FLOAT.\n");
        return;
    }

    root = build_bst(table, (size_t)column_index);
    if (root == NULL)
    {
        if (table->record_count == 0) printf("There are no records.\n");
        else show_error(ERROR_MEMORY_ALLOCATION, NULL);
        return;
    }

    log_event(LOG_INFO, "BST_INDEX_CREATED", column_name);
    do
    {
        printf("\n--- BST INDEX MENU ---\n");
        printf("1. Find exact value\n2. Find value range\n3. Show ascending\n");
        printf("4. Show preorder\n5. Show postorder\n6. Show minimum\n");
        printf("7. Show maximum\n8. Back\nEnter your choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                printf("Enter value: ");
                scanf("%f", &value);
                if (!find_exact_bst(root, value)) printf("No matching value.\n");
                break;
            case 2:
                printf("Enter minimum: ");
                scanf("%f", &minimum);
                printf("Enter maximum: ");
                scanf("%f", &maximum);
                range_bst(root, minimum, maximum);
                break;
            case 3:
                inorder_bst(root);
                break;
            case 4:
                preorder_bst(root);
                break;
            case 5:
                postorder_bst(root);
                break;
            case 6:
                result = minimum_bst(root);
                if (result != NULL) print_bst_node(result);
                break;
            case 7:
                result = maximum_bst(root);
                if (result != NULL) print_bst_node(result);
                break;
            case 8:
                break;
            default:
                printf("Invalid choice.\n");
        }
    } while (choice != 8);

    free_bst(root);
}