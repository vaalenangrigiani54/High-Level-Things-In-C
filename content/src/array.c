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


static bool aux_array_reallocate(T_ARRAY* array, size_t newCapacity) {
    if (!reallocate((__ptr_t*) &array->content, newCapacity * sizeof(__ptr_t)) ||
        !reallocate((__ptr_t*) &array->deepCopied, newCapacity * sizeof(bool))) {
            return false;
    }

    array->capacity = newCapacity;
    return true;
}


static void aux_array_swapElements(T_ARRAY* array, size_t pos1, size_t pos2) {
    if (pos1 == pos2 || pos1 >= array->size || pos2 >= array->size)
        return;

    __ptr_t elemAux = array->content[pos1];
    bool deepAux = array->deepCopied[pos1];
    array->content[pos1] = array->content[pos2];
    array->deepCopied[pos1] = array->deepCopied[pos2];
    array->content[pos2] = elemAux;
    array->deepCopied[pos2] = deepAux;
}


// Merges [begin, mid] and [mid + 1, end]. Buffers must have room for 'end - begin + 1' elements.
static void aux_array_merge(T_ARRAY* array, size_t begin, size_t mid, size_t end, T_FUNC_COMPARE cmp, __ptr_t* elemBuffer, bool* deepBuffer) {
    size_t i_left = begin, i_right = mid + 1, i_aux = 0;

    while (i_left <= mid || i_right <= end) {
        bool takeLeft = (i_right > end) || (i_left <= mid && cmp(array->content[i_left], array->content[i_right]) <= 0);
        size_t i_taken = takeLeft ? i_left++ : i_right++;

        elemBuffer[i_aux] = array->content[i_taken];
        deepBuffer[i_aux] = array->deepCopied[i_taken];
        i_aux++;
    }

    memcpy(array->content + begin, elemBuffer, i_aux * sizeof(__ptr_t));
    memcpy(array->deepCopied + begin, deepBuffer, i_aux * sizeof(bool));
}


static void aux_array_mergeSort(T_ARRAY* array, size_t begin, size_t end, T_FUNC_COMPARE cmp, __ptr_t* elemBuffer, bool* deepBuffer) {
    if (begin >= end) return;

    size_t mid = begin + ((end - begin) >> 1);
    aux_array_mergeSort(array, begin, mid, cmp, elemBuffer, deepBuffer);
    aux_array_mergeSort(array, mid + 1, end, cmp, elemBuffer, deepBuffer);
    aux_array_merge(array, begin, mid, end, cmp, elemBuffer, deepBuffer);
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_ARRAY* new_array(type_t type, size_t initialCapacity) {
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


T_ARRAY* new_array_fromLinkedList(const T_LIST* list) {
    if (list == NULL) return NULL;

    T_ARRAY* array = new_array(list_type(list), list_size(list));
    if (array == NULL) return NULL;

    array->deepCopyMode = list_deepCopyMode(list);
    listIterator_t i = listIter_begin(list);

    while (listIter_hasNext(i)) {
        __ptr_t element = listIter_get(i);

        if (!array_addLast(array, element)) {
            delete_array(array);
            return NULL;
        }

        listIter_next(i);
    }

    return array;
}


T_ARRAY* new_array_fromTuple(const T_TUPLE* tuple) {
    if (tuple == NULL) return NULL;

    T_ARRAY* array = new_array(tuple_type(tuple), tuple_size(tuple));
    if (array == NULL) return NULL;

    array->deepCopyMode = tuple_deepCopyMode(tuple);
    size_t tupleSize = tuple_size(tuple);

    for (size_t i = 0; i < tupleSize; i++) {
        if (!array_addLast(array, tuple_get(tuple, i))) {
            delete_array(array);
            return NULL;
        }
    }

    return array;
}


T_ARRAY* clone_array(const T_ARRAY* array) {
    if (array == NULL) return NULL;

    T_ARRAY* cloned = new_array(array->type, array->capacity);
    if (cloned == NULL) return NULL;

    cloned->deepCopyMode = array->deepCopyMode;
    
    if (!array_extend(cloned, array, false)) {
        delete_array(cloned);
        return NULL;
    }

    return cloned;
}


void delete_array(T_ARRAY* array) {
    if (array == NULL) return;

    array_clear(array);
    free(array->content);
    free(array->deepCopied);
    free(array);
}


int32_t compare_array(const T_ARRAY* array1, const T_ARRAY* array2) {
    if (array1 == NULL || array2 == NULL)
        return compare_pointer(array1, array2);
    
    if (array1->size != array2->size)
        return (array1->size > array2->size) ? 1 : -1;

    int32_t diff = (int32_t) array1->type - (int32_t) array2->type;
    if (diff != 0) return diff;

    T_FUNC_COMPARE cmp = type_getCompareFunction(array1->type);
    if (cmp == NULL) cmp = compare_pointer;

    for (size_t i = 0; i < array1->size; i++) {
        __ptr_t elem1 = array1->content[i];
        __ptr_t elem2 = array2->content[i];

        if (elem1 == NULL || elem2 == NULL)
            diff = compare_pointer(elem1, elem2);
        else
            diff = cmp(elem1, elem2);

        if (diff != 0) return diff;
    }

    return diff;
}


bool array_enableDeepCopyMode(T_ARRAY* array, bool enabled) {
    if (array == NULL) return false;

    array->deepCopyMode = enabled;
    return true;
}


bool array_deepCopyMode(const T_ARRAY* array) {
    return (array == NULL) ? false : array->deepCopyMode;
}


bool array_markElementAsDeepCopied(T_ARRAY* array, size_t pos, bool deepCopied) {
    if (array == NULL || pos >= array->size) return false;

    array->deepCopied[pos] = deepCopied;
    return true;
}


void array_clear(T_ARRAY* array) {
    if (array == NULL) return;

    T_FUNC_DELETE delete = type_getDeleteFunction(array->type);

    while (array->size > 0) {
        __ptr_t element = array_removeLast(array);
        size_t pos_last = array->size;

        if (element != NULL && delete != NULL && array->deepCopied[pos_last]) {
            delete(element);
            array->content[pos_last] = NULL;
            array->deepCopied[pos_last] = false;
        }
    }
}


size_t array_size(const T_ARRAY* array) {
    return (array == NULL) ? 0 : array->size;
}


type_t array_type(const T_ARRAY* array) {
    return (array == NULL) ? TYPE_ARBITRARY : array->type;
}


bool array_add(T_ARRAY* array, __ptr_t element, size_t pos) {
    if (array == NULL || pos > array->size) return false;

    if (array->size == array->capacity) {
        if (!aux_array_reallocate(array, array->capacity * 2))
            return false;
    }

    T_FUNC_CLONE clone = type_getCloneFunction(array->type);
    __ptr_t elemAux = element;
    bool cloned = false;

    if (clone != NULL && element != NULL && array->deepCopyMode) {
        elemAux = clone(element);
        if (elemAux == NULL)
            return false;
        cloned = true;
    }

    for (size_t i = array->size; i > pos; i--) {
        array->content[i] = array->content[i - 1];
        array->deepCopied[i] = array->deepCopied[i - 1];
    }

    array->content[pos] = elemAux;
    array->deepCopied[pos] = cloned;
    array->size++;
    return true;
}


bool array_addFirst(T_ARRAY* array, __ptr_t element) {
    return array_add(array, element, 0);
}


bool array_addLast(T_ARRAY* array, __ptr_t element) {
    if (array == NULL) return false;

    return array_add(array, element, array->size);
}


__ptr_t array_get(const T_ARRAY* array, size_t pos) {
    return (array == NULL || pos >= array->size) ? NULL : array->content[pos];
}


__ptr_t array_getFirst(const T_ARRAY* array) {
    return (array == NULL || array->size == 0) ? NULL : array->content[0];
}


__ptr_t array_getLast(const T_ARRAY* array) {
    return (array == NULL || array->size == 0) ? NULL : array->content[array->size - 1];
}


__ptr_t array_getRandom(const T_ARRAY* array) {
    return (array == NULL || array->size == 0) ? NULL : array->content[(size_t) rand() % array->size];
}


__ptr_t array_remove(T_ARRAY* array, size_t pos) {
    if (array == NULL || pos >= array->size) return NULL;

    __ptr_t removed = array->content[pos];

    for (size_t i = pos; i < array->size - 1; i++) {
        array->content[i] = array->content[i + 1];
        array->deepCopied[i] = array->deepCopied[i + 1];
    }

    array->size--;
    return removed;
}


__ptr_t array_removeFirst(T_ARRAY* array) {
    return array_remove(array, 0);
}


__ptr_t array_removeLast(T_ARRAY* array) {
    if (array == NULL || array->size == 0) return NULL;

    return array_remove(array, array->size - 1);
}


__ptr_t array_find(const T_ARRAY* array, T_FUNC_COMPARE cmp, const __ptr_t criteria, size_t* pos) {
    if (array == NULL) return NULL;

    if (cmp == NULL) cmp = compare_pointer;
    size_t pos_found = 0;

    while (pos_found < array->size && cmp(array->content[pos_found], criteria) != 0)
        pos_found++;

    if (pos != NULL) *pos = pos_found;
    return (pos_found >= array->size) ? NULL : array->content[pos_found];
}


int64_t array_sum(const T_ARRAY* array, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (array == NULL || func == NULL) return -1;

    int64_t sum = 0;
    for (size_t i = 0; i < array->size; i++)
        sum += func(array->content[i], arg);

    return sum;
}


T_ARRAY* array_filter(const T_ARRAY* array, bool (*filter)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (array == NULL || filter == NULL) return NULL;

    T_ARRAY* filtered = new_array(array->type, array->size);
    if (filtered == NULL) return NULL;

    filtered->deepCopyMode = array->deepCopyMode;

    for (size_t i = 0; i < array->size; i++) {
        __ptr_t element = array->content[i];

        if (filter(element, arg)) {
            if (!array_addLast(filtered, element)) {
                delete_array(filtered);
                return NULL;
            }
        }
    }

    return filtered;
}


T_ARRAY* array_extend(T_ARRAY* array, const T_ARRAY* newElements, bool cloneArray) {
    if (array == NULL || newElements == NULL || array->type != newElements->type) return NULL;

    array = cloneArray ? clone_array(array) : array;
    if (array == NULL) return NULL;

    if (newElements->size > array->capacity - array->size) {
        if (!aux_array_reallocate(array, array->size + newElements->size)) {
            if (cloneArray) delete_array(array);
            return NULL;
        }
    }

    bool deepCopyModeAux = array->deepCopyMode;
    array->deepCopyMode = newElements->deepCopyMode;
    funcDelete_t delete = type_getDeleteFunction(array->type);

    for (size_t i = 0; i < newElements->size; i++) {
        __ptr_t element = newElements->content[i];

        if (!array_addLast(array, element)) {
            array->deepCopyMode = deepCopyModeAux;

            if (cloneArray)
                delete_array(array);
            else {
                for (size_t j = 0; j < i; j++) {
                    element = array_removeLast(array);
                    if (delete != NULL && element != NULL && array->deepCopied[array->size])
                        delete(element);
                }
            }

            return NULL;
        }
    }

    array->deepCopyMode = deepCopyModeAux;
    return array;
}


T_ARRAY* array_reverse(T_ARRAY* array, bool cloneArray) {
    array = cloneArray ? clone_array(array) : array;
    if (array == NULL) return NULL;

    size_t limit = array->size >> 1;
    for (size_t i = 0; i < limit; i++)
        aux_array_swapElements(array, i, array->size - i - 1);

    return array;
}


T_ARRAY* array_sort(T_ARRAY* array, bool cloneArray) {
    if (array == NULL) return NULL;

    return array_sortByKey(array, type_getCompareFunction(array->type), cloneArray);
}


T_ARRAY* array_sortByKey(T_ARRAY* array, T_FUNC_COMPARE cmp, bool cloneArray) {
    array = cloneArray ? clone_array(array) : array;
    if (array == NULL) return NULL;

    if (cmp == NULL) cmp = compare_pointer;
    if (array->size < 2) return array;

    // Buffers in the heap: VLAs would overflow the stack with big arrays
    __ptr_t* elemBuffer = malloc(array->size * sizeof(__ptr_t));
    bool* deepBuffer = malloc(array->size * sizeof(bool));
    bool success = (elemBuffer != NULL && deepBuffer != NULL);

    if (success)
        aux_array_mergeSort(array, 0, array->size - 1, cmp, elemBuffer, deepBuffer);

    free(elemBuffer);
    free(deepBuffer);

    if (!success) {
        if (cloneArray) delete_array(array);
        return NULL;
    }

    return array;
}


T_ARRAY* array_shuffle(T_ARRAY* array, bool cloneArray) {
    array = cloneArray ? clone_array(array) : array;
    if (array == NULL) return NULL;

    // Fisher-Yates: every permutation has the same probability
    for (size_t i = array->size; i > 1; i--)
        aux_array_swapElements(array, i - 1, (size_t) rand() % i);

    return array;
}