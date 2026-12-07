#include <collections/hashSet.h>
#include <collections/array.h>
#include <collections/hashTable.h>
#include <comparators.h>

struct __hashSet__ {
    T_HASH_TABLE* hashTable;
    type_t type;
    bool deepCopyMode;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


// Elements to remove are collected first: removing while iterating would break the iterator.
static T_ARRAY* setAux_collectByMembership(const T_HASH_SET* self, const T_HASH_SET* anotherSet, bool containedInAnother) {
    T_ARRAY* collected = Array_new(self->type, HashTable_size(self->hashTable));
    if (collected == NULL) return NULL;

    for (HashSetIter* i = HashSetIter_begin(self); HashSetIter_hasNext(i); HashSetIter_next(i)) {
        __ptr_t element = HashSetIter_get(i);

        if (HashTable_contains(anotherSet->hashTable, element) == containedInAnother && !Array_addLast(collected, element)) {
            HashSetIter_stop(i);
            Array_delete(collected);
            return NULL;
        }
    }

    return collected;
}


// Removed elements are moved to '*excluded' (keeping their ownership) or deleted if 'excluded' is NULL.
static T_HASH_SET* setAux_removeByMembership(T_HASH_SET* self, const T_HASH_SET* anotherSet, bool cloneSet, bool containedInAnother, T_ARRAY** excluded) {
    if (self == NULL || anotherSet == NULL || self->type != anotherSet->type) return NULL;

    T_HASH_SET* result = cloneSet ? HashSet_clone(self) : self;
    if (result == NULL) return NULL;

    T_ARRAY* toRemove = setAux_collectByMembership(result, anotherSet, containedInAnother);
    if (toRemove == NULL) {
        if (cloneSet) HashSet_delete(result);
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


T_HASH_SET* HashSet_new(type_t type, size_t initialCapacity) {
    T_FUNC_DELETE deleteElement = type_getDeleteFunction(type);
    T_FUNC_COMPARE cmpElement = type_getCompareFunction(type);
    T_FUNC_HASH hashElement = type_getHashFunction(type);
    
    if ((type_getCloneFunction(type) != NULL && deleteElement == NULL) ||
        cmpElement == NULL || hashElement == NULL
    ) {
        return NULL;
    }

    T_HASH_SET* set = calloc(1, sizeof(T_HASH_SET));
    if (set == NULL) return NULL;
    
    set->hashTable = HashTable_new(initialCapacity, deleteElement, cmpElement, hashElement);
    if (set->hashTable == NULL) {
        free(set);
        return NULL;
    }

    set->type = type;
    return set;
}


T_HASH_SET* HashSet_clone(const T_HASH_SET* self) {
    if (self == NULL) return NULL;

    T_HASH_SET* cloned = HashSet_new(self->type, HashSet_size(self));
    if (cloned == NULL) return NULL;

    cloned->deepCopyMode = self->deepCopyMode;

    for (HashSetIter* i = HashSetIter_begin(self); HashSetIter_hasNext(i); HashSetIter_next(i)) {
        if (!HashSet_add(cloned, HashSetIter_get(i))) {
            HashSetIter_stop(i);
            HashSet_delete(cloned);
            return NULL;
        }
    }

    return cloned;
}


void HashSet_delete(T_HASH_SET* self) {
    if (self == NULL) return;

    HashTable_delete(self->hashTable);
    free(self);
}


int32_t HashSet_compare(const T_HASH_SET* self, const T_HASH_SET* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);

    int32_t diff = (int32_t) (self->type - other->type);
    if (diff != 0) return diff;
    
    if (HashSet_size(self) != HashSet_size(other))
        return (HashSet_size(self) > HashSet_size(other)) ? 1 : -1;

    return (HashSet_isSubSet(self, other) && HashSet_isSubSet(other, self)) ? 0 : 1;
}


bool HashSet_enableDeepCopyMode(T_HASH_SET* self, bool enabled) {
    if (self == NULL) return false;

    self->deepCopyMode = enabled;
    return true;
}


bool HashSet_isDeepCopyModeEnabled(const T_HASH_SET* self) {
    return (self == NULL) ? false : self->deepCopyMode;
}


void HashSet_clear(T_HASH_SET* self) {
    if (self != NULL)
        HashTable_clear(self->hashTable);
}


size_t HashSet_size(const T_HASH_SET* self) {
    return (self == NULL) ? 0 : HashTable_size(self->hashTable);
}


type_t HashSet_type(const T_HASH_SET* self) {
    return (self == NULL) ? TYPE_ARBITRARY : self->type;
}


bool HashSet_add(T_HASH_SET* self, __ptr_t element) {
    if (self == NULL) return false;

    return (self->deepCopyMode) ?
        HashTable_addCopy(self->hashTable, element, type_getCloneFunction(self->type))
        : HashTable_add(self->hashTable, element);
}


__ptr_t HashSet_getRandom(const T_HASH_SET* self) {
    return (self == NULL) ? NULL : HashTable_getRandom(self->hashTable);
}


__ptr_t HashSet_remove(T_HASH_SET* self, __ptr_t element, bool deleteOriginalElement) {
    return (self == NULL) ? NULL : HashTable_remove(self->hashTable, element, deleteOriginalElement);
}


bool HashSet_contains(const T_HASH_SET* self, const __ptr_t element) {
    return (self == NULL) ? false : HashTable_contains(self->hashTable, element);
}


bool HashSet_isSubSet(const T_HASH_SET* self, const T_HASH_SET* subset) {
    if (self == NULL || subset == NULL || self->type != subset->type) return false;

    for (HashSetIter* i = HashSetIter_begin(subset); HashSetIter_hasNext(i); HashSetIter_next(i)) {
        if (!HashSet_contains(self, HashSetIter_get(i))) {
            HashSetIter_stop(i);
            return false;
        }
    }

    return true;
}


T_HASH_SET* HashSet_union(T_HASH_SET* self, const T_HASH_SET* anotherSet, bool cloneSet) {
    if (self == NULL || anotherSet == NULL || self->type != anotherSet->type) return NULL;

    T_HASH_SET* result = cloneSet ? HashSet_clone(self) : self;
    if (result == NULL) return NULL;

    for (HashSetIter* i = HashSetIter_begin(anotherSet); HashSetIter_hasNext(i); HashSetIter_next(i)) {
        if (!HashSet_add(result, HashSetIter_get(i))) {
            HashSetIter_stop(i);
            if (cloneSet) HashSet_delete(result);
            return NULL;
        }
    }

    return result;
}


T_HASH_SET* HashSet_intersect(T_HASH_SET* self, const T_HASH_SET* anotherSet, bool cloneSet, T_ARRAY** excluded) {
    return setAux_removeByMembership(self, anotherSet, cloneSet, false, excluded);
}


T_HASH_SET* HashSet_difference(T_HASH_SET* self, const T_HASH_SET* anotherSet, bool cloneSet) {
    return setAux_removeByMembership(self, anotherSet, cloneSet, true, NULL);
}


int64_t HashSet_sum(const T_HASH_SET* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (self == NULL || func == NULL) return 0;

    int64_t value = 0;
    for (HashSetIter* i = HashSetIter_begin(self); HashSetIter_hasNext(i); HashSetIter_next(i))
        value += func(HashSetIter_get(i), arg);

    return value;
}


HashSetIter* HashSetIter_begin(const T_HASH_SET* associated) {
    return (associated == NULL) ? NULL : (HashSetIter*) HashTableIter_begin(associated->hashTable);
}


void HashSetIter_stop(HashSetIter* self) {
    HashTableIter_stop((HashTableIter*) self);
}


bool HashSetIter_next(HashSetIter* self) {
    return HashTableIter_next((HashTableIter*) self);
}


bool HashSetIter_hasNext(const HashSetIter* self) {
    return HashTableIter_hasNext((const HashTableIter*) self);
}


__ptr_t HashSetIter_get(const HashSetIter* self) {
    return HashTableIter_get((const HashTableIter*) self);
}