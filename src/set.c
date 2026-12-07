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
static T_ARRAY* setAux_collectByMembership(const T_SET* self, const T_SET* anotherSet, bool containedInAnother) {
    T_ARRAY* collected = Array_new(self->type, HashTable_size(self->hashTable));
    if (collected == NULL) return NULL;

    for (setIter_t i = SetIter_begin(self); SetIter_hasNext(i); SetIter_next(i)) {
        __ptr_t element = SetIter_get(i);

        if (HashTable_contains(anotherSet->hashTable, element) == containedInAnother && !Array_addLast(collected, element)) {
            SetIter_stop(i);
            Array_delete(collected);
            return NULL;
        }
    }

    return collected;
}


// Removed elements are moved to '*excluded' (keeping their ownership) or deleted if 'excluded' is NULL.
static T_SET* setAux_removeByMembership(T_SET* self, const T_SET* anotherSet, bool cloneSet, bool containedInAnother, T_ARRAY** excluded) {
    if (self == NULL || anotherSet == NULL || self->type != anotherSet->type) return NULL;

    T_SET* result = cloneSet ? Set_clone(self) : self;
    if (result == NULL) return NULL;

    T_ARRAY* toRemove = setAux_collectByMembership(result, anotherSet, containedInAnother);
    if (toRemove == NULL) {
        if (cloneSet) Set_delete(result);
        return NULL;
    }

    for (size_t i = 0; i < Array_size(toRemove); i++) {
        __ptr_t element = Array_get(toRemove, i);

        if (excluded == NULL)
            HashTable_remove(result->hashTable, element, true);
        else {
            Array_markElementAsDeepCopied(toRemove, i, HashTable_isDeepCopied(result->hashTable, element));
            HashTable_remove(result->hashTable, element, false);
        }
    }

    if (excluded == NULL)
        Array_delete(toRemove);
    else
        *excluded = toRemove;

    return result;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_SET* Set_new(type_t type, size_t initialCapacity) {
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
    
    set->hashTable = HashTable_new(initialCapacity, deleteElement, cmpElement, hashElement);
    if (set->hashTable == NULL) {
        free(set);
        return NULL;
    }

    set->type = type;
    return set;
}


T_SET* Set_clone(const T_SET* self) {
    if (self == NULL) return NULL;

    T_SET* cloned = Set_new(self->type, Set_size(self));
    if (cloned == NULL) return NULL;

    cloned->deepCopyMode = self->deepCopyMode;

    for (setIter_t i = SetIter_begin(self); SetIter_hasNext(i); SetIter_next(i)) {
        if (!Set_add(cloned, SetIter_get(i))) {
            SetIter_stop(i);
            Set_delete(cloned);
            return NULL;
        }
    }

    return cloned;
}


void Set_delete(T_SET* self) {
    if (self == NULL) return;

    HashTable_delete(self->hashTable);
    free(self);
}


int32_t Set_compare(const T_SET* self, const T_SET* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);

    int32_t diff = (int32_t) (self->type - other->type);
    if (diff != 0) return diff;
    
    if (Set_size(self) != Set_size(other))
        return (Set_size(self) > Set_size(other)) ? 1 : -1;

    return (Set_isSubSet(self, other) && Set_isSubSet(other, self)) ? 0 : 1;
}


bool Set_enableDeepCopyMode(T_SET* self, bool enabled) {
    if (self == NULL) return false;

    self->deepCopyMode = enabled;
    return true;
}


bool Set_isDeepCopyModeEnabled(const T_SET* self) {
    return (self == NULL) ? false : self->deepCopyMode;
}


void Set_clear(T_SET* self) {
    if (self != NULL)
        HashTable_clear(self->hashTable);
}


size_t Set_size(const T_SET* self) {
    return (self == NULL) ? 0 : HashTable_size(self->hashTable);
}


type_t Set_type(const T_SET* self) {
    return (self == NULL) ? TYPE_ARBITRARY : self->type;
}


bool Set_add(T_SET* self, __ptr_t element) {
    if (self == NULL) return false;

    return (self->deepCopyMode) ?
        HashTable_addCopy(self->hashTable, element, type_getCloneFunction(self->type))
        : HashTable_add(self->hashTable, element);
}


__ptr_t Set_getRandom(const T_SET* self) {
    return (self == NULL) ? NULL : HashTable_getRandom(self->hashTable);
}


__ptr_t Set_remove(T_SET* self, __ptr_t element, bool deleteOriginalElement) {
    return (self == NULL) ? NULL : HashTable_remove(self->hashTable, element, deleteOriginalElement);
}


bool Set_contains(const T_SET* self, const __ptr_t element) {
    return (self == NULL) ? false : HashTable_contains(self->hashTable, element);
}


bool Set_isSubSet(const T_SET* self, const T_SET* subset) {
    if (self == NULL || subset == NULL || self->type != subset->type) return false;

    for (setIter_t i = SetIter_begin(subset); SetIter_hasNext(i); SetIter_next(i)) {
        if (!Set_contains(self, SetIter_get(i))) {
            SetIter_stop(i);
            return false;
        }
    }

    return true;
}


T_SET* Set_union(T_SET* self, const T_SET* anotherSet, bool cloneSet) {
    if (self == NULL || anotherSet == NULL || self->type != anotherSet->type) return NULL;

    T_SET* result = cloneSet ? Set_clone(self) : self;
    if (result == NULL) return NULL;

    for (setIter_t i = SetIter_begin(anotherSet); SetIter_hasNext(i); SetIter_next(i)) {
        if (!Set_add(result, SetIter_get(i))) {
            SetIter_stop(i);
            if (cloneSet) Set_delete(result);
            return NULL;
        }
    }

    return result;
}


T_SET* Set_intersect(T_SET* self, const T_SET* anotherSet, bool cloneSet, T_ARRAY** excluded) {
    return setAux_removeByMembership(self, anotherSet, cloneSet, false, excluded);
}


T_SET* Set_difference(T_SET* self, const T_SET* anotherSet, bool cloneSet) {
    return setAux_removeByMembership(self, anotherSet, cloneSet, true, NULL);
}


int64_t Set_sum(const T_SET* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (self == NULL || func == NULL) return 0;

    int64_t value = 0;
    for (setIter_t i = SetIter_begin(self); SetIter_hasNext(i); SetIter_next(i))
        value += func(SetIter_get(i), arg);

    return value;
}


setIter_t SetIter_begin(const T_SET* associated) {
    return (associated == NULL) ? NULL : (setIter_t) HashIter_begin(associated->hashTable);
}


void SetIter_stop(setIter_t self) {
    HashIter_stop((hashIter_t) self);
}


bool SetIter_next(setIter_t self) {
    return HashIter_next((hashIter_t) self);
}


bool SetIter_hasNext(const setIter_t self) {
    return HashIter_hasNext((const hashIter_t) self);
}


__ptr_t SetIter_get(const setIter_t self) {
    return HashIter_get((const hashIter_t) self);
}