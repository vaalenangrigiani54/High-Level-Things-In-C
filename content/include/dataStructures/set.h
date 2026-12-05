#ifndef SET_DATA_STRUCTURE_H
#define SET_DATA_STRUCTURE_H

#include <dataStructures/types.h>
#include <moreTypes_advanced.h>

typedef struct __setIter__* setIter_t;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_SET* new_set(type_t type, size_t initialCapacity);

// clone_set(), delete_set(), and compare_set() declared in <dataStructures/types.h>

bool set_enableDeepCopyMode(T_SET* set, bool enabled);

bool set_isDeepCopyModeEnabled(const T_SET* set);

void set_clear(T_SET* set);

size_t set_size(const T_SET* set);

type_t set_type(const T_SET* set);

bool set_add(T_SET* set, __ptr_t element);

__ptr_t set_getRandom(const T_SET* set);
#define set_getRandom_(set, type_cast) *(type_cast*) set_getRandom(set)

__ptr_t set_remove(T_SET* set, __ptr_t element, bool deleteOriginalElement);

bool set_contains(const T_SET* set, const __ptr_t element);

bool set_isSubSet(const T_SET* set, const T_SET* subset);

// For union, intersect and difference: 'set' is modified in place, unless 'cloneSet' (a modified clone is returned).
// NULL is returned if any set is NULL, their types differ, or memory fails (in place: 'set' may be partially modified).
T_SET* set_union(T_SET* set, const T_SET* anotherSet, bool cloneSet);

// Elements not in 'anotherSet' are moved to a new array in '*excluded' (with their ownership), or deleted if NULL.
T_SET* set_intersect(T_SET* set, const T_SET* anotherSet, bool cloneSet, T_ARRAY** excluded);

T_SET* set_difference(T_SET* set, const T_SET* anotherSet, bool cloneSet);

int64_t set_sum(const T_SET* set, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

setIter_t setIter_begin(const T_SET* associated);

void setIter_stop(setIter_t iter);

bool setIter_next(setIter_t iter);

bool setIter_hasNext(const setIter_t iter);

__ptr_t setIter_get(const setIter_t iter);
#define setIter_get_(iter, type_cast) *(type_cast*) setIter_get(iter)


#endif // SET_DATA_STRUCTURE_H