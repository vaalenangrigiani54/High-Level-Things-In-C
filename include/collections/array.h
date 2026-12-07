#ifndef ARRAY_COLLECTION_H
#define ARRAY_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>


/*===================================================================================================*/
/*----------------------------------------- BASIC FUNCTIONS -----------------------------------------*/
/*===================================================================================================*/

T_ARRAY* Array_new(type_t type, size_t initialCapacity);

T_ARRAY* Array_newFromLinkedList(const T_LIST* list);

T_ARRAY* Array_newFromTuple(const T_TUPLE* tuple);

// Array_clone(), Array_delete() and Array_compare() declared in <collections/types.h>

bool Array_enableDeepCopyMode(T_ARRAY* self, bool enabled);

bool Array_deepCopyMode(const T_ARRAY* self);

bool Array_markElementAsDeepCopied(T_ARRAY* self, size_t pos, bool deepCopied);

void Array_clear(T_ARRAY* self);

size_t Array_size(const T_ARRAY* self);

type_t Array_type(const T_ARRAY* self);

bool Array_add(T_ARRAY* self, __ptr_t element, size_t pos);

bool Array_addFirst(T_ARRAY* self, __ptr_t element);

bool Array_addLast(T_ARRAY* self, __ptr_t element);

__ptr_t Array_get(const T_ARRAY* self, size_t pos);
#define Array_get_(self, pos, type_cast) *(type_cast*) Array_get(self, pos)

__ptr_t Array_getFirst(const T_ARRAY* self);
#define Array_getFirst_(self, type_cast) *(type_cast*) Array_getFirst(self)

__ptr_t Array_getLast(const T_ARRAY* self);
#define Array_getLast_(self, type_cast) *(type_cast*) Array_getLast(self)

__ptr_t Array_getRandom(const T_ARRAY* self);
#define Array_getRandom_(self, type_cast) *(type_cast*) Array_getRandom(self)

__ptr_t Array_remove(T_ARRAY* self, size_t pos);
#define Array_remove_(self, pos, type_cast) *(type_cast*) Array_remove(self, pos)

__ptr_t Array_removeFirst(T_ARRAY* self);
#define Array_removeFirst_(self, type_cast) *(type_cast*) Array_removeFirst(self)

__ptr_t Array_removeLast(T_ARRAY* self);
#define Array_removeLast_(self, type_cast) *(type_cast*) Array_removeLast(self)


/*===================================================================================================*/
/*----------------------------------------- EXTRA UTILITIES -----------------------------------------*/
/*===================================================================================================*/

__ptr_t Array_find(const T_ARRAY* self, T_FUNC_COMPARE cmp, const __ptr_t criteria, size_t* pos);
#define Array_find_(self, cmp, criteria, pos, type_cast) *(type_cast*) Array_find(self, (T_FUNC_COMPARE) cmp, criteria, pos)

int64_t Array_sum(const T_ARRAY* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg);

T_ARRAY* Array_filter(const T_ARRAY* self, bool (*filter)(__ptr_t, __ptr_t), __ptr_t arg);

T_ARRAY* Array_extend(T_ARRAY* self, const T_ARRAY* newElements, bool cloneArray);

T_ARRAY* Array_reverse(T_ARRAY* self, bool cloneArray);

T_ARRAY* Array_sort(T_ARRAY* self, bool cloneArray);

T_ARRAY* Array_sortByKey(T_ARRAY* self, T_FUNC_COMPARE cmp, bool cloneArray);

T_ARRAY* Array_shuffle(T_ARRAY* self, bool cloneArray);


#endif // ARRAY_COLLECTION_H