#ifndef HASH_TABLE_DATA_STRUCTURE_H
#define HASH_TABLE_DATA_STRUCTURE_H

#include <dataStructures/types.h>
#include <moreTypes_advanced.h>
#include <comparators.h>
#include <hash.h>

typedef struct __hashTableIter__* hashIter_t;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_HASH_TABLE* new_hashTable(size_t initialCapacity, T_FUNC_DELETE deleteElement, T_FUNC_COMPARE cmpElement, T_FUNC_HASH hashElement);

// delete_hashTable() declared in <dataStructures/types.h>

size_t hashTable_size(const T_HASH_TABLE* table);

bool hashTable_add(T_HASH_TABLE* table, __ptr_t element);

bool hashTable_addCopy(T_HASH_TABLE* table, __ptr_t element, T_FUNC_CLONE copyElement);

__ptr_t hashTable_get(const T_HASH_TABLE* table, __ptr_t element);
#define hashTable_get_(table, type_cast) *(type_cast*) hashTable_get(table)

__ptr_t hashTable_getRandom(const T_HASH_TABLE* table);
#define hashTable_getRandom_(table, type_cast) *(type_cast*) hashTable_getRandom(table)

bool hashTable_contains(const T_HASH_TABLE* table, __ptr_t element);

__ptr_t hashTable_remove(T_HASH_TABLE* table, __ptr_t element, bool deleteOriginalElement);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

hashIter_t hashIter_begin(const T_HASH_TABLE* associated);

void hashIter_stop(hashIter_t iter);

bool hashIter_next(hashIter_t iter);

bool hashIter_hasNext(const hashIter_t iter);

__ptr_t hashIter_get(const hashIter_t iter);
#define hashIter_get_(iter, type_cast) *(type_cast*) hashIter_get(iter)


#endif // HASH_TABLE_DATA_STRUCTURE_H