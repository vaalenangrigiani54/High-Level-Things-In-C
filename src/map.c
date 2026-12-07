#include <collections/map.h>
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

struct __map__ {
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


static mapEntry_t* create_mapEntry(const T_MAP* self, __ptr_t key, __ptr_t value, type_t valueType) {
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


static mapEntry_t* mapAux_findEntry(const T_MAP* self, const __ptr_t key) {
    if (self == NULL || key == NULL) return NULL;

    mapEntry_t probe = { .key = (__ptr_t) key, .keyType = self->keyType };
    return HashTable_get(self->content, &probe);
}


static const mapEntry_t* mapAux_iterEntry(const mapIter_t self) {
    return HashIter_get((hashIter_t) self);
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_MAP* Map_new(type_t keyType, size_t initialCapacity) {
    if (type_getCompareFunction(keyType) == NULL || type_getHashFunction(keyType) == NULL)
        return NULL;

    T_MAP* map = calloc(1, sizeof(T_MAP));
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


T_MAP* Map_clone(const T_MAP* self) {
    if (self == NULL) return NULL;

    T_MAP* cloned = Map_new(self->keyType, HashTable_size(self->content));
    if (cloned == NULL) return NULL;

    cloned->keyDeepCopyMode = self->keyDeepCopyMode;
    cloned->valueDeepCopyMode = self->valueDeepCopyMode;

    for (hashIter_t i = HashIter_begin(self->content); HashIter_hasNext(i); HashIter_next(i)) {
        const mapEntry_t* entry = HashIter_get(i);

        if (!Map_add(cloned, entry->key, entry->value, entry->valueType, NULL)) {
            HashIter_stop(i);
            Map_delete(cloned);
            return NULL;
        }
    }

    return cloned;
}


void Map_delete(T_MAP* self) {
    if (self == NULL) return;

    Map_clear(self);
    HashTable_delete(self->content);
    free(self);
}


int32_t Map_compare(const T_MAP* self, const T_MAP* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);

    int32_t diff = (int32_t) self->keyType - (int32_t) other->keyType;
    if (diff != 0) return diff;

    size_t size1 = HashTable_size(self->content);
    size_t size2 = HashTable_size(other->content);
    if (size1 != size2)
        return (size1 > size2) ? 1 : -1;

    for (hashIter_t i = HashIter_begin(self->content); HashIter_hasNext(i) && diff == 0; HashIter_next(i)) {
        const mapEntry_t* entry1 = HashIter_get(i);
        const mapEntry_t* entry2 = mapAux_findEntry(other, entry1->key);

        if (entry2 == NULL)
            diff = 1;
        else if (entry1->valueType != entry2->valueType)
            diff = (int32_t) entry1->valueType - (int32_t) entry2->valueType;
        else
            diff = mapAux_compareValues(entry1->value, entry2->value, entry1->valueType);

        if (diff != 0) HashIter_stop(i);
    }

    return diff;
}


bool Map_enableKeyDeepCopyMode(T_MAP* self, bool enabled) {
    if (self == NULL) return false;

    self->keyDeepCopyMode = enabled;
    return true;
}


bool Map_enableValueDeepCopyMode(T_MAP* self, bool enabled) {
    if (self == NULL) return false;

    self->valueDeepCopyMode = enabled;
    return true;
}


void Map_clear(T_MAP* self) {
    if (self == NULL) return;

    // The table doesn't own the entries, so they are deleted here
    for (hashIter_t i = HashIter_begin(self->content); HashIter_hasNext(i); HashIter_next(i))
        delete_mapEntry(HashIter_get(i));

    HashTable_clear(self->content);
}


size_t Map_size(const T_MAP* self) {
    return (self == NULL) ? 0 : HashTable_size(self->content);
}


type_t Map_keyType(const T_MAP* self) {
    return (self == NULL) ? TYPE_ARBITRARY : self->keyType;
}


type_t Map_valueType(const T_MAP* self, const __ptr_t key) {
    const mapEntry_t* entry = mapAux_findEntry(self, key);
    return (entry == NULL) ? TYPE_ARBITRARY : entry->valueType;
}


bool Map_add(T_MAP* self, __ptr_t key, __ptr_t value, type_t valueType, __ptr_t* oldValue) {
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


__ptr_t Map_get(const T_MAP* self, const __ptr_t key) {
    const mapEntry_t* entry = mapAux_findEntry(self, key);
    return (entry == NULL) ? NULL : entry->value;
}


bool Map_remove(T_MAP* self, const __ptr_t key, __ptr_t* removed) {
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


bool Map_contains(const T_MAP* self, const __ptr_t key) {
    return mapAux_findEntry(self, key) != NULL;
}


mapIter_t MapIter_begin(const T_MAP* associated) {
    return (associated == NULL) ? NULL : (mapIter_t) HashIter_begin(associated->content);
}


void MapIter_stop(mapIter_t self) {
    HashIter_stop((hashIter_t) self);
}


bool MapIter_next(mapIter_t self) {
    return HashIter_next((hashIter_t) self);
}


bool MapIter_hasNext(const mapIter_t self) {
    return HashIter_hasNext((const hashIter_t) self);
}


const __ptr_t MapIter_getKey(const mapIter_t self) {
    const mapEntry_t* entry = mapAux_iterEntry(self);
    return (entry == NULL) ? NULL : entry->key;
}


__ptr_t MapIter_getValue(const mapIter_t self) {
    const mapEntry_t* entry = mapAux_iterEntry(self);
    return (entry == NULL) ? NULL : entry->value;
}


type_t MapIter_getValueType(const mapIter_t self) {
    const mapEntry_t* entry = mapAux_iterEntry(self);
    return (entry == NULL) ? TYPE_ARBITRARY : entry->valueType;
}
