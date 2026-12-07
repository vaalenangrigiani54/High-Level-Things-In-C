#ifndef SET_COLLECTION_H
#define SET_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>

typedef struct __setIter__* setIter_t;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_SET* Set_new(type_t type, size_t initialCapacity);

// Set_clone(), Set_delete(), and Set_compare() declared in <collections/types.h>

bool Set_enableDeepCopyMode(T_SET* self, bool enabled);

bool Set_isDeepCopyModeEnabled(const T_SET* self);

void Set_clear(T_SET* self);

size_t Set_size(const T_SET* self);

type_t Set_type(const T_SET* self);

bool Set_add(T_SET* self, __ptr_t element);

__ptr_t Set_getRandom(const T_SET* self);
#define Set_getRandom_(self, type_cast) *(type_cast*) Set_getRandom(self)

__ptr_t Set_remove(T_SET* self, __ptr_t element, bool deleteOriginalElement);

bool Set_contains(const T_SET* self, const __ptr_t element);

bool Set_isSubSet(const T_SET* self, const T_SET* subset);

// For union, intersect and difference: 'self' is modified in place, unless 'cloneSet' (a modified clone is returned).
// NULL is returned if any set is NULL, their types differ, or memory fails (in place: 'self' may be partially modified).
T_SET* Set_union(T_SET* self, const T_SET* anotherSet, bool cloneSet);

// Elements not in 'anotherSet' are moved to a new array in '*excluded' (with their ownership), or deleted if NULL.
T_SET* Set_intersect(T_SET* self, const T_SET* anotherSet, bool cloneSet, T_ARRAY** excluded);

T_SET* Set_difference(T_SET* self, const T_SET* anotherSet, bool cloneSet);

int64_t Set_sum(const T_SET* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

setIter_t SetIter_begin(const T_SET* associated);

void SetIter_stop(setIter_t self);

bool SetIter_next(setIter_t self);

bool SetIter_hasNext(const setIter_t self);

__ptr_t SetIter_get(const setIter_t self);
#define SetIter_get_(self, type_cast) *(type_cast*) SetIter_get(self)


#endif // SET_COLLECTION_H