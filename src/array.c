#include <collections/array.h>
#include <collections/list.h>
#include <collections/tuple.h>
#include <ioExtras.h>
#include <comparators.h>
#include <string.h>

struct __array__ {
    __ptr_t* content;
    size_t size;
    size_t capacity;
    bool* deepCopied;
    type_t type;
    bool deepCopyMode;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


static bool aux_array_reallocate(T_ARRAY* self, size_t newCapacity) {
    if (!reallocate((__ptr_t*) &self->content, newCapacity * sizeof(__ptr_t)) ||
        !reallocate((__ptr_t*) &self->deepCopied, newCapacity * sizeof(bool))) {
            return false;
    }

    self->capacity = newCapacity;
    return true;
}


static void aux_array_swapElements(T_ARRAY* self, size_t pos1, size_t pos2) {
    if (pos1 == pos2 || pos1 >= self->size || pos2 >= self->size)
        return;

    __ptr_t elemAux = self->content[pos1];
    bool deepAux = self->deepCopied[pos1];
    self->content[pos1] = self->content[pos2];
    self->deepCopied[pos1] = self->deepCopied[pos2];
    self->content[pos2] = elemAux;
    self->deepCopied[pos2] = deepAux;
}


// Merges [begin, mid] and [mid + 1, end]. Buffers must have room for 'end - begin + 1' elements.
static void aux_array_merge(T_ARRAY* self, size_t begin, size_t mid, size_t end, T_FUNC_COMPARE cmp, __ptr_t* elemBuffer, bool* deepBuffer) {
    size_t i_left = begin, i_right = mid + 1, i_aux = 0;

    while (i_left <= mid || i_right <= end) {
        bool takeLeft = (i_right > end) || (i_left <= mid && cmp(self->content[i_left], self->content[i_right]) <= 0);
        size_t i_taken = takeLeft ? i_left++ : i_right++;

        elemBuffer[i_aux] = self->content[i_taken];
        deepBuffer[i_aux] = self->deepCopied[i_taken];
        i_aux++;
    }

    memcpy(self->content + begin, elemBuffer, i_aux * sizeof(__ptr_t));
    memcpy(self->deepCopied + begin, deepBuffer, i_aux * sizeof(bool));
}


static void aux_array_mergeSort(T_ARRAY* self, size_t begin, size_t end, T_FUNC_COMPARE cmp, __ptr_t* elemBuffer, bool* deepBuffer) {
    if (begin >= end) return;

    size_t mid = begin + ((end - begin) >> 1);
    aux_array_mergeSort(self, begin, mid, cmp, elemBuffer, deepBuffer);
    aux_array_mergeSort(self, mid + 1, end, cmp, elemBuffer, deepBuffer);
    aux_array_merge(self, begin, mid, end, cmp, elemBuffer, deepBuffer);
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_ARRAY* Array_new(type_t type, size_t initialCapacity) {
    if (initialCapacity < 4) initialCapacity = 4;

    T_ARRAY* array = malloc(sizeof(T_ARRAY));
    if (array == NULL) return NULL;

    array->content = calloc(initialCapacity, sizeof(__ptr_t));
    array->deepCopied = calloc(initialCapacity, sizeof(bool));
    if (array->content == NULL || array->deepCopied == NULL) {
        free(array->content);
        free(array->deepCopied);
        free(array);
        return NULL;
    }

    array->size = 0;
    array->capacity = initialCapacity;
    array->type = type;
    array->deepCopyMode = false;
    return array;
}


T_ARRAY* Array_newFromLinkedList(const T_LIST* list) {
    if (list == NULL) return NULL;

    T_ARRAY* array = Array_new(List_type(list), List_size(list));
    if (array == NULL) return NULL;

    array->deepCopyMode = List_deepCopyMode(list);
    listIterator_t i = ListIter_begin(list);

    while (ListIter_hasNext(i)) {
        __ptr_t element = ListIter_get(i);

        if (!Array_addLast(array, element)) {
            Array_delete(array);
            return NULL;
        }

        ListIter_next(i);
    }

    return array;
}


T_ARRAY* Array_newFromTuple(const T_TUPLE* tuple) {
    if (tuple == NULL) return NULL;

    T_ARRAY* array = Array_new(Tuple_type(tuple), Tuple_size(tuple));
    if (array == NULL) return NULL;

    array->deepCopyMode = Tuple_deepCopyMode(tuple);
    size_t tupleSize = Tuple_size(tuple);

    for (size_t i = 0; i < tupleSize; i++) {
        if (!Array_addLast(array, Tuple_get(tuple, i))) {
            Array_delete(array);
            return NULL;
        }
    }

    return array;
}


T_ARRAY* Array_clone(const T_ARRAY* self) {
    if (self == NULL) return NULL;

    T_ARRAY* cloned = Array_new(self->type, self->capacity);
    if (cloned == NULL) return NULL;

    cloned->deepCopyMode = self->deepCopyMode;
    
    if (!Array_extend(cloned, self, false)) {
        Array_delete(cloned);
        return NULL;
    }

    return cloned;
}


void Array_delete(T_ARRAY* self) {
    if (self == NULL) return;

    Array_clear(self);
    free(self->content);
    free(self->deepCopied);
    free(self);
}


int32_t Array_compare(const T_ARRAY* self, const T_ARRAY* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);
    
    if (self->size != other->size)
        return (self->size > other->size) ? 1 : -1;

    int32_t diff = (int32_t) self->type - (int32_t) other->type;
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

    return diff;
}


bool Array_enableDeepCopyMode(T_ARRAY* self, bool enabled) {
    if (self == NULL) return false;

    self->deepCopyMode = enabled;
    return true;
}


bool Array_deepCopyMode(const T_ARRAY* self) {
    return (self == NULL) ? false : self->deepCopyMode;
}


bool Array_markElementAsDeepCopied(T_ARRAY* self, size_t pos, bool deepCopied) {
    if (self == NULL || pos >= self->size) return false;

    self->deepCopied[pos] = deepCopied;
    return true;
}


void Array_clear(T_ARRAY* self) {
    if (self == NULL) return;

    T_FUNC_DELETE delete = type_getDeleteFunction(self->type);

    while (self->size > 0) {
        __ptr_t element = Array_removeLast(self);
        size_t pos_last = self->size;

        if (element != NULL && delete != NULL && self->deepCopied[pos_last]) {
            delete(element);
            self->content[pos_last] = NULL;
            self->deepCopied[pos_last] = false;
        }
    }
}


size_t Array_size(const T_ARRAY* self) {
    return (self == NULL) ? 0 : self->size;
}


type_t Array_type(const T_ARRAY* self) {
    return (self == NULL) ? TYPE_ARBITRARY : self->type;
}


bool Array_add(T_ARRAY* self, __ptr_t element, size_t pos) {
    if (self == NULL || pos > self->size) return false;

    if (self->size == self->capacity) {
        if (!aux_array_reallocate(self, self->capacity * 2))
            return false;
    }

    T_FUNC_CLONE clone = type_getCloneFunction(self->type);
    __ptr_t elemAux = element;
    bool cloned = false;

    if (clone != NULL && element != NULL && self->deepCopyMode) {
        elemAux = clone(element);
        if (elemAux == NULL)
            return false;
        cloned = true;
    }

    for (size_t i = self->size; i > pos; i--) {
        self->content[i] = self->content[i - 1];
        self->deepCopied[i] = self->deepCopied[i - 1];
    }

    self->content[pos] = elemAux;
    self->deepCopied[pos] = cloned;
    self->size++;
    return true;
}


bool Array_addFirst(T_ARRAY* self, __ptr_t element) {
    return Array_add(self, element, 0);
}


bool Array_addLast(T_ARRAY* self, __ptr_t element) {
    if (self == NULL) return false;

    return Array_add(self, element, self->size);
}


__ptr_t Array_get(const T_ARRAY* self, size_t pos) {
    return (self == NULL || pos >= self->size) ? NULL : self->content[pos];
}


__ptr_t Array_getFirst(const T_ARRAY* self) {
    return (self == NULL || self->size == 0) ? NULL : self->content[0];
}


__ptr_t Array_getLast(const T_ARRAY* self) {
    return (self == NULL || self->size == 0) ? NULL : self->content[self->size - 1];
}


__ptr_t Array_getRandom(const T_ARRAY* self) {
    return (self == NULL || self->size == 0) ? NULL : self->content[(size_t) rand() % self->size];
}


__ptr_t Array_remove(T_ARRAY* self, size_t pos) {
    if (self == NULL || pos >= self->size) return NULL;

    __ptr_t removed = self->content[pos];

    for (size_t i = pos; i < self->size - 1; i++) {
        self->content[i] = self->content[i + 1];
        self->deepCopied[i] = self->deepCopied[i + 1];
    }

    self->size--;
    return removed;
}


__ptr_t Array_removeFirst(T_ARRAY* self) {
    return Array_remove(self, 0);
}


__ptr_t Array_removeLast(T_ARRAY* self) {
    if (self == NULL || self->size == 0) return NULL;

    return Array_remove(self, self->size - 1);
}


__ptr_t Array_find(const T_ARRAY* self, T_FUNC_COMPARE cmp, const __ptr_t criteria, size_t* pos) {
    if (self == NULL) return NULL;

    if (cmp == NULL) cmp = compare_pointer;
    size_t pos_found = 0;

    while (pos_found < self->size && cmp(self->content[pos_found], criteria) != 0)
        pos_found++;

    if (pos != NULL) *pos = pos_found;
    return (pos_found >= self->size) ? NULL : self->content[pos_found];
}


int64_t Array_sum(const T_ARRAY* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (self == NULL || func == NULL) return -1;

    int64_t sum = 0;
    for (size_t i = 0; i < self->size; i++)
        sum += func(self->content[i], arg);

    return sum;
}


T_ARRAY* Array_filter(const T_ARRAY* self, bool (*filter)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (self == NULL || filter == NULL) return NULL;

    T_ARRAY* filtered = Array_new(self->type, self->size);
    if (filtered == NULL) return NULL;

    filtered->deepCopyMode = self->deepCopyMode;

    for (size_t i = 0; i < self->size; i++) {
        __ptr_t element = self->content[i];

        if (filter(element, arg)) {
            if (!Array_addLast(filtered, element)) {
                Array_delete(filtered);
                return NULL;
            }
        }
    }

    return filtered;
}


T_ARRAY* Array_extend(T_ARRAY* self, const T_ARRAY* newElements, bool cloneArray) {
    if (self == NULL || newElements == NULL || self->type != newElements->type) return NULL;

    self = cloneArray ? Array_clone(self) : self;
    if (self == NULL) return NULL;

    if (newElements->size > self->capacity - self->size) {
        if (!aux_array_reallocate(self, self->size + newElements->size)) {
            if (cloneArray) Array_delete(self);
            return NULL;
        }
    }

    bool deepCopyModeAux = self->deepCopyMode;
    self->deepCopyMode = newElements->deepCopyMode;
    funcDelete_t delete = type_getDeleteFunction(self->type);

    for (size_t i = 0; i < newElements->size; i++) {
        __ptr_t element = newElements->content[i];

        if (!Array_addLast(self, element)) {
            self->deepCopyMode = deepCopyModeAux;

            if (cloneArray)
                Array_delete(self);
            else {
                for (size_t j = 0; j < i; j++) {
                    element = Array_removeLast(self);
                    if (delete != NULL && element != NULL && self->deepCopied[self->size])
                        delete(element);
                }
            }

            return NULL;
        }
    }

    self->deepCopyMode = deepCopyModeAux;
    return self;
}


T_ARRAY* Array_reverse(T_ARRAY* self, bool cloneArray) {
    self = cloneArray ? Array_clone(self) : self;
    if (self == NULL) return NULL;

    size_t limit = self->size >> 1;
    for (size_t i = 0; i < limit; i++)
        aux_array_swapElements(self, i, self->size - i - 1);

    return self;
}


T_ARRAY* Array_sort(T_ARRAY* self, bool cloneArray) {
    if (self == NULL) return NULL;

    return Array_sortByKey(self, type_getCompareFunction(self->type), cloneArray);
}


T_ARRAY* Array_sortByKey(T_ARRAY* self, T_FUNC_COMPARE cmp, bool cloneArray) {
    self = cloneArray ? Array_clone(self) : self;
    if (self == NULL) return NULL;

    if (cmp == NULL) cmp = compare_pointer;
    if (self->size < 2) return self;

    // Buffers in the heap: VLAs would overflow the stack with big arrays
    __ptr_t* elemBuffer = malloc(self->size * sizeof(__ptr_t));
    bool* deepBuffer = malloc(self->size * sizeof(bool));
    bool success = (elemBuffer != NULL && deepBuffer != NULL);

    if (success)
        aux_array_mergeSort(self, 0, self->size - 1, cmp, elemBuffer, deepBuffer);

    free(elemBuffer);
    free(deepBuffer);

    if (!success) {
        if (cloneArray) Array_delete(self);
        return NULL;
    }

    return self;
}


T_ARRAY* Array_shuffle(T_ARRAY* self, bool cloneArray) {
    self = cloneArray ? Array_clone(self) : self;
    if (self == NULL) return NULL;

    // Fisher-Yates: every permutation has the same probability
    for (size_t i = self->size; i > 1; i--)
        aux_array_swapElements(self, i - 1, (size_t) rand() % i);

    return self;
}