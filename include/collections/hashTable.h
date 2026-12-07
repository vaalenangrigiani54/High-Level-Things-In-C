#ifndef HASH_TABLE_COLLECTION_H
#define HASH_TABLE_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>
#include <comparators.h>
#include <hash.h>

typedef struct __hashTableIter__ HashTableIter;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_HASH_TABLE* HashTable_new(size_t initialCapacity, T_FUNC_DELETE deleteElement, T_FUNC_COMPARE cmpElement, T_FUNC_HASH hashElement);

// HashTable_delete() declared in <collections/types.h>

void HashTable_clear(T_HASH_TABLE* self);

size_t HashTable_size(const T_HASH_TABLE* self);

bool HashTable_add(T_HASH_TABLE* self, __ptr_t element);

bool HashTable_addCopy(T_HASH_TABLE* self, __ptr_t element, T_FUNC_CLONE copyElement);

__ptr_t HashTable_get(const T_HASH_TABLE* self, const __ptr_t element);
#define HashTable_get_(self, element, type_cast) *(type_cast*) HashTable_get(self, element)

__ptr_t HashTable_getRandom(const T_HASH_TABLE* self);
#define HashTable_getRandom_(self, type_cast) *(type_cast*) HashTable_getRandom(self)

bool HashTable_contains(const T_HASH_TABLE* self, const __ptr_t element);

bool HashTable_isDeepCopied(const T_HASH_TABLE* self, const __ptr_t element);

// Returns the removed element, or NULL if it was not found or it was deleted (deep copied and 'deleteOriginalElement').
__ptr_t HashTable_remove(T_HASH_TABLE* self, const __ptr_t element, bool deleteOriginalElement);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

HashTableIter* HashTableIter_begin(const T_HASH_TABLE* associated);

void HashTableIter_stop(HashTableIter* self);

bool HashTableIter_next(HashTableIter* self);

bool HashTableIter_hasNext(const HashTableIter* self);

__ptr_t HashTableIter_get(const HashTableIter* self);
#define HashTableIter_get_(self, type_cast) *(type_cast*) HashTableIter_get(self)


#endif // HASH_TABLE_COLLECTION_H