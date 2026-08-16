#ifndef INDEX_H
#define INDEX_H

#include "database.h"

#define INDEX_BUCKET_COUNT 101

typedef struct IndexNode
{
    unsigned int id;
    Record *record;
    struct IndexNode *next;
} IndexNode;

typedef struct HashIndex
{
    IndexNode **buckets;
    size_t bucket_count;
} HashIndex;

typedef struct BSTNode
{
    float key;
    Record *record;
    struct BSTNode *left;
    struct BSTNode *right;
} BSTNode;

int create_index(Table *table);
int rebuild_index(Table *table);
int add_record_to_index(Table *table, Record *record);
void remove_record_from_index(Table *table, unsigned int id);
Record *find_record_by_id(const Table *table, unsigned int id);
void free_index(Table *table);
void bst_index_menu(Database *database);

#endif