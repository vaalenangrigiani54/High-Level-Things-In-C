#ifndef TUPLE_COLLECTION_H
#define TUPLE_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

// Tuple_clone(), Tuple_delete(), Tuple_compare() and Tuple_hash() declared in <collections/types.h>

T_TUPLE* Tuple_new(size_t size, bool cloneElements, type_t type, ...);

T_TUPLE* Tuple_newFromArray(const T_ARRAY* array);

T_TUPLE* Tuple_newFromLinkedList(const T_LIST* list);

bool Tuple_enableDeepCopyMode(T_TUPLE* self, bool enabled);

bool Tuple_deepCopyMode(const T_TUPLE* self);

size_t Tuple_size(const T_TUPLE* self);

type_t Tuple_type(const T_TUPLE* self);

__ptr_t Tuple_get(const T_TUPLE* self, size_t pos);
#define Tuple_get_(self, pos, type_cast) *(type_cast*) Tuple_get(self, pos)

__ptr_t Tuple_getFirst(const T_TUPLE* self);
#define Tuple_getFirst_(self, type_cast) *(type_cast*) Tuple_getFirst(self)

__ptr_t Tuple_getLast(const T_TUPLE* self);
#define Tuple_getLast_(self, type_cast) *(type_cast*) Tuple_getLast(self)

__ptr_t Tuple_getRandom(const T_TUPLE* self);
#define Tuple_getRandom_(self, type_cast) *(type_cast*) Tuple_getRandom(self)

__ptr_t Tuple_find(const T_TUPLE* self, T_FUNC_COMPARE cmp, const __ptr_t criteria, size_t* pos);
#define Tuple_find_(self, cmp, criteria, pos, type_cast) *(type_cast*) Tuple_find(self, (T_FUNC_COMPARE) cmp, criteria, pos)

int64_t Tuple_sum(const T_TUPLE* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg);


#endif // TUPLE_COLLECTION_H