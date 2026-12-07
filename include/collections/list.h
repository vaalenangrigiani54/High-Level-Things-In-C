#ifndef LIST_COLLECTION_H
#define LIST_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>

#ifndef listIterator_t
    #define listIterator_t struct __listIter__*
#endif


/*===================================================================================================*/
/*----------------------------------------- BASIC FUNCTIONS -----------------------------------------*/
/*===================================================================================================*/

T_LIST* List_new(type_t type);

T_LIST* List_newFromArray(const T_ARRAY* array);

T_LIST* List_newFromTuple(const T_TUPLE* tuple);

// List_clone(), List_delete() and List_compare() declared in <collections/types.h>

bool List_enableDeepCopyMode(T_LIST* self, bool enabled);

bool List_deepCopyMode(const T_LIST* self);

bool List_markElementAsDeepCopied(T_LIST* self, size_t pos, bool deepCopied);

void List_clear(T_LIST* self);

size_t List_size(const T_LIST* self);

type_t List_type(const T_LIST* self);

bool List_add(T_LIST* self, __ptr_t element, size_t pos);

bool List_addFirst(T_LIST* self, __ptr_t element);

bool List_addLast(T_LIST* self, __ptr_t element);

__ptr_t List_get(const T_LIST* self, size_t pos);
#define List_get_(self, pos, type_cast) *(type_cast*) List_get(self, pos)

__ptr_t List_getFirst(const T_LIST* self);
#define List_getFirst_(self, type_cast) *(type_cast*) List_getFirst(self)

__ptr_t List_getLast(const T_LIST* self);
#define List_getLast_(self, type_cast) *(type_cast*) List_getLast(self)

__ptr_t List_getRandom(const T_LIST* self);
#define List_getRandom_(self, type_cast) *(type_cast*) List_getRandom(self)

__ptr_t List_remove(T_LIST* self, size_t pos);
#define List_remove_(self, pos, type_cast) *(type_cast*) List_remove(self, pos)

__ptr_t List_removeFirst(T_LIST* self);
#define List_removeFirst_(self, type_cast) *(type_cast*) List_removeFirst(self)

__ptr_t List_removeLast(T_LIST* self);
#define List_removeLast_(self, type_cast) *(type_cast*) List_removeLast(self)


/*===================================================================================================*/
/*----------------------------------------- EXTRA UTILITIES -----------------------------------------*/
/*===================================================================================================*/

__ptr_t List_find(const T_LIST* self, T_FUNC_COMPARE cmp, const __ptr_t criteria, size_t* pos);
#define List_find_(self, cmp, criteria, pos, type_cast) *(type_cast*) List_find(self, (T_FUNC_COMPARE) cmp, criteria, pos)

int64_t List_sum(const T_LIST* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg);

T_LIST* List_filter(const T_LIST* self, bool (*filter)(__ptr_t, __ptr_t), __ptr_t arg);

T_LIST* List_extendLeft(T_LIST* self, const T_LIST* newElements, bool cloneList);

T_LIST* List_extendRight(T_LIST* self, const T_LIST* newElements, bool cloneList);

T_LIST* List_reverse(T_LIST* self, bool cloneList);

T_LIST* List_sort(T_LIST* self, bool cloneList);

T_LIST* List_sortByKey(T_LIST* self, T_FUNC_COMPARE cmp, bool cloneList);

T_LIST* List_shuffle(T_LIST* self, bool cloneList);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

listIterator_t ListIter_begin(const T_LIST* associated);

listIterator_t ListIter_end(const T_LIST* associated);

bool ListIter_next(listIterator_t self);

bool ListIter_back(listIterator_t self);

bool ListIter_hasNext(const listIterator_t self);

__ptr_t ListIter_get(const listIterator_t self);
#define ListIter_get_(self, type_cast) *(type_cast*) ListIter_get(self)

size_t ListIter_getPos(const listIterator_t self);


#endif // LIST_COLLECTION_H