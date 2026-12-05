#include <collections/set.h>
#include <collections/array.h>
#include <collections/hashTable.h>
#include <comparators.h>

struct __set__ {
    T_HASH_TABLE* hashTable;
    type_t type;
    bool deepCopyMode;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


// Elements to remove are collected first: removing while iterating would break the iterator.
static T_ARRAY* setAux_collectByMembership(const T_SET* set, const T_SET* anotherSet, bool containedInAnother) {
    T_ARRAY* collected = new_array(set->type, hashTable_size(set->hashTable));
    if (collected == NULL) return NULL;

    for (setIter_t i = setIter_begin(set); setIter_hasNext(i); setIter_next(i)) {
        __ptr_t element = setIter_get(i);

        if (hashTable_contains(anotherSet->hashTable, element) == containedInAnother && !array_addLast(collected, element)) {
            setIter_stop(i);
            delete_array(collected);
            return NULL;
        }
    }

    return collected;
}


// Removed elements are moved to '*excluded' (keeping their ownership) or deleted if 'excluded' is NULL.
static T_SET* setAux_removeByMembership(T_SET* set, const T_SET* anotherSet, bool cloneSet, bool containedInAnother, T_ARRAY** excluded) {
    if (set == NULL || anotherSet == NULL || set->type != anotherSet->type) return NULL;

    T_SET* result = cloneSet ? clone_set(set) : set;
    if (result == NULL) return NULL;

    T_ARRAY* toRemove = setAux_collectByMembership(result, anotherSet, containedInAnother);
    if (toRemove == NULL) {
        if (cloneSet) delete_set(result);
        return NULL;
    }

    for (size_t i = 0; i < array_size(toRemove); i++) {
        __ptr_t element = array_get(toRemove, i);

        if (excluded == NULL)
            hashTable_remove(result->hashTable, element, true);
        else {
            array_markElementAsDeepCopied(toRemove, i, hashTable_isDeepCopied(result->hashTable, element));
            hashTable_remove(result->hashTable, element, false);
        }
    }

    if (excluded == NULL)
        delete_array(toRemove);
    else
        *excluded = toRemove;

    return result;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_SET* new_set(type_t type, size_t initialCapacity) {
    T_FUNC_DELETE deleteElement = type_getDeleteFunction(type);
    T_FUNC_COMPARE cmpElement = type_getCompareFunction(type);
    T_FUNC_HASH hashElement = type_getHashFunction(type);
    
    if ((type_getCloneFunction(type) != NULL && deleteElement == NULL) ||
        cmpElement == NULL || hashElement == NULL
    ) {
        return NULL;
    }

    T_SET* set = calloc(1, sizeof(T_SET));
    if (set == NULL) return NULL;
    
    set->hashTable = new_hashTable(initialCapacity, deleteElement, cmpElement, hashElement);
    if (set->hashTable == NULL) {
        free(set);
        return NULL;
    }

    set->type = type;
    return set;
}


T_SET* clone_set(const T_SET* set) {
    if (set == NULL) return NULL;

    T_SET* cloned = new_set(set->type, set_size(set));
    if (cloned == NULL) return NULL;

    cloned->deepCopyMode = set->deepCopyMode;

    for (setIter_t i = setIter_begin(set); setIter_hasNext(i); setIter_next(i)) {
        if (!set_add(cloned, setIter_get(i))) {
            setIter_stop(i);
            delete_set(cloned);
            return NULL;
        }
    }

    return cloned;
}


void delete_set(T_SET* set) {
    if (set == NULL) return;

    delete_hashTable(set->hashTable);
    free(set);
}


int32_t compare_set(const T_SET* set1, const T_SET* set2) {
    if (set1 == NULL || set2 == NULL)
        return compare_pointer(set1, set2);

    int32_t diff = (int32_t) (set1->type - set2->type);
    if (diff != 0) return diff;
    
    if (set_size(set1) != set_size(set2))
        return (set_size(set1) > set_size(set2)) ? 1 : -1;

    return (set_isSubSet(set1, set2) && set_isSubSet(set2, set1)) ? 0 : 1;
}


bool set_enableDeepCopyMode(T_SET* set, bool enabled) {
    if (set == NULL) return false;

    set->deepCopyMode = enabled;
    return true;
}


bool set_isDeepCopyModeEnabled(const T_SET* set) {
    return (set == NULL) ? false : set->deepCopyMode;
}


void set_clear(T_SET* set) {
    if (set != NULL)
        hashTable_clear(set->hashTable);
}


size_t set_size(const T_SET* set) {
    return (set == NULL) ? 0 : hashTable_size(set->hashTable);
}


type_t set_type(const T_SET* set) {
    return (set == NULL) ? TYPE_ARBITRARY : set->type;
}


bool set_add(T_SET* set, __ptr_t element) {
    if (set == NULL) return false;

    return (set->deepCopyMode) ?
        hashTable_addCopy(set->hashTable, element, type_getCloneFunction(set->type))
        : hashTable_add(set->hashTable, element);
}


__ptr_t set_getRandom(const T_SET* set) {
    return (set == NULL) ? NULL : hashTable_getRandom(set->hashTable);
}


__ptr_t set_remove(T_SET* set, __ptr_t element, bool deleteOriginalElement) {
    return (set == NULL) ? NULL : hashTable_remove(set->hashTable, element, deleteOriginalElement);
}


bool set_contains(const T_SET* set, const __ptr_t element) {
    return (set == NULL) ? false : hashTable_contains(set->hashTable, element);
}


bool set_isSubSet(const T_SET* set, const T_SET* subset) {
    if (set == NULL || subset == NULL || set->type != subset->type) return false;

    for (setIter_t i = setIter_begin(subset); setIter_hasNext(i); setIter_next(i)) {
        if (!set_contains(set, setIter_get(i))) {
            setIter_stop(i);
            return false;
        }
    }

    return true;
}


T_SET* set_union(T_SET* set, const T_SET* anotherSet, bool cloneSet) {
    if (set == NULL || anotherSet == NULL || set->type != anotherSet->type) return NULL;

    T_SET* result = cloneSet ? clone_set(set) : set;
    if (result == NULL) return NULL;

    for (setIter_t i = setIter_begin(anotherSet); setIter_hasNext(i); setIter_next(i)) {
        if (!set_add(result, setIter_get(i))) {
            setIter_stop(i);
            if (cloneSet) delete_set(result);
            return NULL;
        }
    }

    return result;
}


T_SET* set_intersect(T_SET* set, const T_SET* anotherSet, bool cloneSet, T_ARRAY** excluded) {
    return setAux_removeByMembership(set, anotherSet, cloneSet, false, excluded);
}


T_SET* set_difference(T_SET* set, const T_SET* anotherSet, bool cloneSet) {
    return setAux_removeByMembership(set, anotherSet, cloneSet, true, NULL);
}


int64_t set_sum(const T_SET* set, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (set == NULL || func == NULL) return 0;

    int64_t value = 0;
    for (setIter_t i = setIter_begin(set); setIter_hasNext(i); setIter_next(i))
        value += func(setIter_get(i), arg);

    return value;
}


setIter_t setIter_begin(const T_SET* associated) {
    return (associated == NULL) ? NULL : (setIter_t) hashIter_begin(associated->hashTable);
}


void setIter_stop(setIter_t iter) {
    hashIter_stop((hashIter_t) iter);
}


bool setIter_next(setIter_t iter) {
    return hashIter_next((hashIter_t) iter);
}


bool setIter_hasNext(const setIter_t iter) {
    return hashIter_hasNext((const hashIter_t) iter);
}


__ptr_t setIter_get(const setIter_t iter) {
    return hashIter_get((const hashIter_t) iter);
}