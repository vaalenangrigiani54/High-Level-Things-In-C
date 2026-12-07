#include <collections/tuple.h>
#include <collections/array.h>
#include <collections/list.h>
#include <comparators.h>
#include <hash.h>
#include <stdarg.h>

struct __tuple__ {
    __ptr_t* content;
    size_t size;
    type_t type;
    
    bool deepCopiedElements;
    bool deepCopyMode;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


T_TUPLE* tupleAux_alloc(size_t size, type_t type, bool deepCopiedElements) {
    if (size <= 1) return NULL;

    T_TUPLE* tuple = malloc(sizeof(T_TUPLE));
    if (tuple == NULL) return NULL;

    tuple->content = calloc(size, sizeof(__ptr_t));
    if (tuple->content == NULL) {
        free(tuple);
        return NULL;
    }

    tuple->size = size;
    tuple->type = type;
    tuple->deepCopiedElements = deepCopiedElements;
    tuple->deepCopyMode = false;
    return tuple;
}


bool tupleAux_setElementAtPos(T_TUPLE* self, __ptr_t element, size_t pos, T_FUNC_CLONE clone) {
    if (clone != NULL && element != NULL && self->deepCopiedElements) {
        element = clone(element);
        if (element == NULL)
            return false;
    }

    self->content[pos] = element;
    return true;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_TUPLE* Tuple_new(size_t size, bool cloneElements, type_t type, ...) {
    T_TUPLE* tuple = tupleAux_alloc(size, type, cloneElements);
    if (tuple == NULL) return NULL;

    T_FUNC_CLONE clone = type_getCloneFunction(type);
    va_list elements;
    va_start(elements, type);

    for (size_t i = 0; i < size; i++) {
        if (!tupleAux_setElementAtPos(tuple, va_arg(elements, __ptr_t), i, clone)) {
            Tuple_delete(tuple);
            return NULL;
        }
    }

    va_end(elements);
    return tuple;
}


T_TUPLE* Tuple_newFromArray(const T_ARRAY* array) {
    if (array == NULL) return NULL;

    T_TUPLE* tuple = tupleAux_alloc(Array_size(array), Array_type(array), Array_deepCopyMode(array));
    if (tuple == NULL) return NULL;

    tuple->deepCopyMode = tuple->deepCopiedElements;
    T_FUNC_CLONE clone = type_getCloneFunction(tuple->type);

    for (size_t i = 0; i < tuple->size; i++) {
        if (!tupleAux_setElementAtPos(tuple, Array_get(array, i), i, clone)) {
            Tuple_delete(tuple);
            return NULL;
        }
    }

    return tuple;
}


T_TUPLE* Tuple_newFromLinkedList(const T_LIST* list) {
    if (list == NULL) return NULL;

    T_TUPLE* tuple = tupleAux_alloc(List_size(list), List_type(list), List_deepCopyMode(list));
    if (tuple == NULL) return NULL;

    tuple->deepCopyMode = tuple->deepCopiedElements;
    T_FUNC_CLONE clone = type_getCloneFunction(tuple->type);
    listIterator_t i = ListIter_begin(list);

    while (ListIter_hasNext(i)) {
        __ptr_t element = ListIter_get(i);
        size_t pos = ListIter_getPos(i);

        if (!tupleAux_setElementAtPos(tuple, element, pos, clone)) {
            Tuple_delete(tuple);
            return NULL;
        }

        ListIter_next(i);
    }

    return tuple;
}


T_TUPLE* Tuple_clone(const T_TUPLE* self) {
    if (self == NULL) return NULL;

    T_TUPLE* cloned = tupleAux_alloc(self->size, self->type, self->deepCopiedElements);
    if (cloned == NULL) return NULL;

    cloned->deepCopyMode = self->deepCopyMode;
    T_FUNC_CLONE clone = type_getCloneFunction(self->type);

    // Elements are only cloned if the original tuple owns them (see tupleAux_setElementAtPos)
    for (size_t i = 0; i < self->size; i++) {
        if (!tupleAux_setElementAtPos(cloned, self->content[i], i, clone)) {
            Tuple_delete(cloned);
            return NULL;
        }
    }

    return cloned;
}


void Tuple_delete(T_TUPLE* self) {
    if (self == NULL) return;

    T_FUNC_DELETE delete = type_getDeleteFunction(self->type);

    for (size_t i = 0; i < self->size; i++) {
        __ptr_t element = self->content[i];

        if (element != NULL && delete != NULL && self->deepCopiedElements)
            delete(element);
    }

    free(self->content);
    free(self);
}


int32_t Tuple_compare(const T_TUPLE* self, const T_TUPLE* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);

    int32_t diff = (int32_t) (self->size - other->size);
    if (diff != 0) return diff;

    diff = (int32_t) (self->type - other->type);
    if (diff != 0) return diff;

    T_FUNC_COMPARE cmp = type_getCompareFunction(self->type);
    if (cmp == NULL) cmp = compare_pointer;

    for (size_t i = 0; i < self->size; i++) {
        __ptr_t elem1 = self->content[i];
        __ptr_t elem2 = other->content[i];

        if (elem1 == NULL || elem2 == NULL)
            diff = compare_pointer(elem1, elem2);
        else
            diff = cmp(elem1, elem2);

        if (diff != 0) return diff;
    }

    return 0;
}


uint64_t Tuple_hash(const T_TUPLE* self) {
    if (self == NULL) return 0;

    T_FUNC_HASH hash = type_getHashFunction(self->type);
    if (hash == NULL) hash = hash_pointer;

    uint64_t n = 1469598103934665603ULL;
    uint64_t partial, null_hash = 0x9e3779b97f4a7c15ULL;
    void* element;

    for (size_t i = 0; i < self->size; i++) {
        element = self->content[i];
        partial = (element == NULL) ? null_hash : hash(element);
        n ^= partial + null_hash + (n << 6) + (n >> 2);
    }

    return n;
}


bool Tuple_enableDeepCopyMode(T_TUPLE* self, bool enabled) {
    if (self == NULL) return false;

    self->deepCopyMode = enabled;
    return true;
}


bool Tuple_deepCopyMode(const T_TUPLE* self) {
    return (self == NULL) ? false : self->deepCopyMode;
}


size_t Tuple_size(const T_TUPLE* self) {
    return (self == NULL) ? 0 : self->size;
}


type_t Tuple_type(const T_TUPLE* self) {
    return (self == NULL) ? 0 : self->type;
}


__ptr_t Tuple_get(const T_TUPLE* self, size_t pos) {
    return Array_get((T_ARRAY*) self, pos);
}


__ptr_t Tuple_getFirst(const T_TUPLE* self) {
    return Array_getFirst((T_ARRAY*) self);
}


__ptr_t Tuple_getLast(const T_TUPLE* self) {
    return Array_getLast((T_ARRAY*) self);
}


__ptr_t Tuple_getRandom(const T_TUPLE* self) {
    return Array_getRandom((T_ARRAY*) self);
}


__ptr_t Tuple_find(const T_TUPLE* self, T_FUNC_COMPARE cmp, const __ptr_t criteria, size_t* pos) {
    return Array_find((T_ARRAY*) self, cmp, criteria, pos);
}


int64_t Tuple_sum(const T_TUPLE* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg) {
    return Array_sum((T_ARRAY*) self, func, arg);
}