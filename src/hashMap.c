#include <collections/hashMap.h>
#include <collections/hashTable.h>
#include <comparators.h>

typedef struct __mapEntry__ {
    __ptr_t key;
    __ptr_t value;
    type_t keyType;
    type_t valueType;
    bool keyDeepCopied;
    bool valueDeepCopied;
} mapEntry_t;

struct __hashMap__ {
    T_HASH_TABLE* content;
    type_t keyType;
    bool keyDeepCopyMode;
    bool valueDeepCopyMode;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


// The element is only cloned if the type can be cloned and deleted. Otherwise, it is stored as it is.
static bool mapAux_cloneIfNeeded(__ptr_t* element, type_t type, bool deepCopyMode, bool* deepCopied) {
    *deepCopied = false;

    T_FUNC_CLONE clone = type_getCloneFunction(type);
    if (!deepCopyMode || *element == NULL || clone == NULL || type_getDeleteFunction(type) == NULL)
        return true;

    __ptr_t copy = clone(*element);
    if (copy == NULL) return false;

    *element = copy;
    *deepCopied = true;
    return true;
}


static void mapAux_deleteIfOwned(__ptr_t element, type_t type, bool deepCopied) {
    if (element != NULL && deepCopied)
        type_getDeleteFunction(type)(element);
}


static int32_t mapAux_compareValues(const __ptr_t value1, const __ptr_t value2, type_t valueType) {
    T_FUNC_COMPARE cmp = type_getCompareFunction(valueType);

    if (cmp == NULL || value1 == NULL || value2 == NULL)
        return compare_pointer(value1, value2);

    return cmp(value1, value2);
}



/*===================================================================================================*/
/*----------------------------------------- ENTRY FUNCTIONS -----------------------------------------*/
/*===================================================================================================*/


static void delete_mapEntry(mapEntry_t* entry) {
    mapAux_deleteIfOwned(entry->key, entry->keyType, entry->keyDeepCopied);
    mapAux_deleteIfOwned(entry->value, entry->valueType, entry->valueDeepCopied);
    free(entry);
}


static mapEntry_t* create_mapEntry(const T_HASH_MAP* self, __ptr_t key, __ptr_t value, type_t valueType) {
    mapEntry_t* entry = calloc(1, sizeof(mapEntry_t));
    if (entry == NULL) return NULL;

    entry->key = key;
    entry->keyType = self->keyType;
    if (!mapAux_cloneIfNeeded(&entry->key, entry->keyType, self->keyDeepCopyMode, &entry->keyDeepCopied)) {
        free(entry);
        return NULL;
    }

    entry->value = value;
    entry->valueType = valueType;
    if (!mapAux_cloneIfNeeded(&entry->value, entry->valueType, self->valueDeepCopyMode, &entry->valueDeepCopied)) {
        entry->value = NULL;
        delete_mapEntry(entry);
        return NULL;
    }

    return entry;
}


// Entries are compared and hashed only by their keys
static int32_t compare_mapEntry(const __ptr_t entry1, const __ptr_t entry2) {
    const mapEntry_t* a1 = entry1;
    const mapEntry_t* a2 = entry2;
    return type_getCompareFunction(a1->keyType)(a1->key, a2->key);
}


static uint64_t hash_mapEntry(const __ptr_t entry) {
    const mapEntry_t* a = entry;
    return type_getHashFunction(a->keyType)(a->key);
}


static mapEntry_t* mapAux_findEntry(const T_HASH_MAP* self, const __ptr_t key) {
    if (self == NULL || key == NULL) return NULL;

    mapEntry_t probe = { .key = (__ptr_t) key, .keyType = self->keyType };
    return HashTable_get(self->content, &probe);
}


static const mapEntry_t* mapAux_iterEntry(const HashMapIter* self) {
    return HashTableIter_get((HashTableIter*) self);
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_HASH_MAP* HashMap_new(type_t keyType, size_t initialCapacity) {
    if (type_getCompareFunction(keyType) == NULL || type_getHashFunction(keyType) == NULL)
        return NULL;

    T_HASH_MAP* map = calloc(1, sizeof(T_HASH_MAP));
    if (map == NULL) return NULL;

    map->content = HashTable_new(initialCapacity, NULL, compare_mapEntry, hash_mapEntry);
    if (map->content == NULL) {
        free(map);
        return NULL;
    }

    map->keyType = keyType;
    map->keyDeepCopyMode = true;
    return map;
}


T_HASH_MAP* HashMap_clone(const T_HASH_MAP* self) {
    if (self == NULL) return NULL;

    T_HASH_MAP* cloned = HashMap_new(self->keyType, HashTable_size(self->content));
    if (cloned == NULL) return NULL;

    cloned->keyDeepCopyMode = self->keyDeepCopyMode;
    cloned->valueDeepCopyMode = self->valueDeepCopyMode;

    for (HashTableIter* i = HashTableIter_begin(self->content); HashTableIter_hasNext(i); HashTableIter_next(i)) {
        const mapEntry_t* entry = HashTableIter_get(i);

        if (!HashMap_add(cloned, entry->key, entry->value, entry->valueType, NULL)) {
            HashTableIter_stop(i);
            HashMap_delete(cloned);
            return NULL;
        }
    }

    return cloned;
}


void HashMap_delete(T_HASH_MAP* self) {
    if (self == NULL) return;

    HashMap_clear(self);
    HashTable_delete(self->content);
    free(self);
}


int32_t HashMap_compare(const T_HASH_MAP* self, const T_HASH_MAP* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);

    int32_t diff = (int32_t) self->keyType - (int32_t) other->keyType;
    if (diff != 0) return diff;

    size_t size1 = HashTable_size(self->content);
    size_t size2 = HashTable_size(other->content);
    if (size1 != size2)
        return (size1 > size2) ? 1 : -1;

    for (HashTableIter* i = HashTableIter_begin(self->content); HashTableIter_hasNext(i) && diff == 0; HashTableIter_next(i)) {
        const mapEntry_t* entry1 = HashTableIter_get(i);
        const mapEntry_t* entry2 = mapAux_findEntry(other, entry1->key);

        if (entry2 == NULL)
            diff = 1;
        else if (entry1->valueType != entry2->valueType)
            diff = (int32_t) entry1->valueType - (int32_t) entry2->valueType;
        else
            diff = mapAux_compareValues(entry1->value, entry2->value, entry1->valueType);

        if (diff != 0) HashTableIter_stop(i);
    }

    return diff;
}


bool HashMap_enableKeyDeepCopyMode(T_HASH_MAP* self, bool enabled) {
    if (self == NULL) return false;

    self->keyDeepCopyMode = enabled;
    return true;
}


bool HashMap_enableValueDeepCopyMode(T_HASH_MAP* self, bool enabled) {
    if (self == NULL) return false;

    self->valueDeepCopyMode = enabled;
    return true;
}


void HashMap_clear(T_HASH_MAP* self) {
    if (self == NULL) return;

    // The table doesn't own the entries, so they are deleted here
    for (HashTableIter* i = HashTableIter_begin(self->content); HashTableIter_hasNext(i); HashTableIter_next(i))
        delete_mapEntry(HashTableIter_get(i));

    HashTable_clear(self->content);
}


size_t HashMap_size(const T_HASH_MAP* self) {
    return (self == NULL) ? 0 : HashTable_size(self->content);
}


type_t HashMap_keyType(const T_HASH_MAP* self) {
    return (self == NULL) ? TYPE_ARBITRARY : self->keyType;
}


type_t HashMap_valueType(const T_HASH_MAP* self, const __ptr_t key) {
    const mapEntry_t* entry = mapAux_findEntry(self, key);
    return (entry == NULL) ? TYPE_ARBITRARY : entry->valueType;
}


bool HashMap_add(T_HASH_MAP* self, __ptr_t key, __ptr_t value, type_t valueType, __ptr_t* oldValue) {
    if (self == NULL || key == NULL) return false;

    mapEntry_t* entry = mapAux_findEntry(self, key);

    if (entry == NULL) {
        entry = create_mapEntry(self, key, value, valueType);
        if (entry == NULL) return false;

        if (!HashTable_add(self->content, entry)) {
            delete_mapEntry(entry);
            return false;
        }

        if (oldValue != NULL) *oldValue = NULL;
        return true;
    }

    // Existing key: its value is replaced
    bool deepCopied;
    if (!mapAux_cloneIfNeeded(&value, valueType, self->valueDeepCopyMode, &deepCopied))
        return false;

    if (oldValue != NULL)
        *oldValue = entry->value;
    else
        mapAux_deleteIfOwned(entry->value, entry->valueType, entry->valueDeepCopied);

    entry->value = value;
    entry->valueType = valueType;
    entry->valueDeepCopied = deepCopied;
    return true;
}


__ptr_t HashMap_get(const T_HASH_MAP* self, const __ptr_t key) {
    const mapEntry_t* entry = mapAux_findEntry(self, key);
    return (entry == NULL) ? NULL : entry->value;
}


bool HashMap_remove(T_HASH_MAP* self, const __ptr_t key, __ptr_t* removed) {
    if (self == NULL || key == NULL) return false;

    mapEntry_t probe = { .key = (__ptr_t) key, .keyType = self->keyType };
    mapEntry_t* entry = HashTable_remove(self->content, &probe, false);
    if (entry == NULL) return false;

    // The value's ownership passes to the caller
    if (removed != NULL) {
        *removed = entry->value;
        entry->valueDeepCopied = false;
    }

    delete_mapEntry(entry);
    return true;
}


bool HashMap_contains(const T_HASH_MAP* self, const __ptr_t key) {
    return mapAux_findEntry(self, key) != NULL;
}


HashMapIter* HashMapIter_begin(const T_HASH_MAP* associated) {
    return (associated == NULL) ? NULL : (HashMapIter*) HashTableIter_begin(associated->content);
}


void HashMapIter_stop(HashMapIter* self) {
    HashTableIter_stop((HashTableIter*) self);
}


bool HashMapIter_next(HashMapIter* self) {
    return HashTableIter_next((HashTableIter*) self);
}


bool HashMapIter_hasNext(const HashMapIter* self) {
    return HashTableIter_hasNext((const HashTableIter*) self);
}


const __ptr_t HashMapIter_getKey(const HashMapIter* self) {
    const mapEntry_t* entry = mapAux_iterEntry(self);
    return (entry == NULL) ? NULL : entry->key;
}


__ptr_t HashMapIter_getValue(const HashMapIter* self) {
    const mapEntry_t* entry = mapAux_iterEntry(self);
    return (entry == NULL) ? NULL : entry->value;
}


type_t HashMapIter_getValueType(const HashMapIter* self) {
    const mapEntry_t* entry = mapAux_iterEntry(self);
    return (entry == NULL) ? TYPE_ARBITRARY : entry->valueType;
}
