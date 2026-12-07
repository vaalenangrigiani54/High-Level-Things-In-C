#ifndef HASH_SET_COLLECTION_H
#define HASH_SET_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>

typedef struct __hashSetIter__ HashSetIter;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_HASH_SET* HashSet_new(type_t type, size_t initialCapacity);

// HashSet_clone(), HashSet_delete(), and HashSet_compare() declared in <collections/types.h>

bool HashSet_enableDeepCopyMode(T_HASH_SET* self, bool enabled);

bool HashSet_isDeepCopyModeEnabled(const T_HASH_SET* self);

void HashSet_clear(T_HASH_SET* self);

size_t HashSet_size(const T_HASH_SET* self);

type_t HashSet_type(const T_HASH_SET* self);

bool HashSet_add(T_HASH_SET* self, __ptr_t element);

__ptr_t HashSet_getRandom(const T_HASH_SET* self);
#define HashSet_getRandom_(self, type_cast) *(type_cast*) HashSet_getRandom(self)

__ptr_t HashSet_remove(T_HASH_SET* self, __ptr_t element, bool deleteOriginalElement);

bool HashSet_contains(const T_HASH_SET* self, const __ptr_t element);

bool HashSet_isSubSet(const T_HASH_SET* self, const T_HASH_SET* subset);

// For union, intersect and difference: 'self' is modified in place, unless 'cloneSet' (a modified clone is returned).
// NULL is returned if any set is NULL, their types differ, or memory fails (in place: 'self' may be partially modified).
T_HASH_SET* HashSet_union(T_HASH_SET* self, const T_HASH_SET* anotherSet, bool cloneSet);

// Elements not in 'anotherSet' are moved to a new array in '*excluded' (with their ownership), or deleted if NULL.
T_HASH_SET* HashSet_intersect(T_HASH_SET* self, const T_HASH_SET* anotherSet, bool cloneSet, T_ARRAY** excluded);

T_HASH_SET* HashSet_difference(T_HASH_SET* self, const T_HASH_SET* anotherSet, bool cloneSet);

int64_t HashSet_sum(const T_HASH_SET* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

HashSetIter* HashSetIter_begin(const T_HASH_SET* associated);

void HashSetIter_stop(HashSetIter* self);

bool HashSetIter_next(HashSetIter* self);

bool HashSetIter_hasNext(const HashSetIter* self);

__ptr_t HashSetIter_get(const HashSetIter* self);
#define HashSetIter_get_(self, type_cast) *(type_cast*) HashSetIter_get(self)


#endif // HASH_SET_COLLECTION_H