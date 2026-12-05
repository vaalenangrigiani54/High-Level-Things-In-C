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


static mapEntry_t* create_mapEntry(const T_MAP* map, __ptr_t key, __ptr_t value, type_t valueType) {
    mapEntry_t* entry = calloc(1, sizeof(mapEntry_t));
    if (entry == NULL) return NULL;

    entry->key = key;
    entry->keyType = map->keyType;
    if (!mapAux_cloneIfNeeded(&entry->key, entry->keyType, map->keyDeepCopyMode, &entry->keyDeepCopied)) {
        free(entry);
        return NULL;
    }

    entry->value = value;
    entry->valueType = valueType;
    if (!mapAux_cloneIfNeeded(&entry->value, entry->valueType, map->valueDeepCopyMode, &entry->valueDeepCopied)) {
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


static mapEntry_t* mapAux_findEntry(const T_MAP* map, const __ptr_t key) {
    if (map == NULL || key == NULL) return NULL;

    mapEntry_t probe = { .key = (__ptr_t) key, .keyType = map->keyType };
    return hashTable_get(map->content, &probe);
}


static const mapEntry_t* mapAux_iterEntry(const mapIter_t iter) {
    return hashIter_get((hashIter_t) iter);
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_MAP* new_map(type_t keyType, size_t initialCapacity) {
    if (type_getCompareFunction(keyType) == NULL || type_getHashFunction(keyType) == NULL)
        return NULL;

    T_MAP* map = calloc(1, sizeof(T_MAP));
    if (map == NULL) return NULL;

    map->content = new_hashTable(initialCapacity, NULL, compare_mapEntry, hash_mapEntry);
    if (map->content == NULL) {
        free(map);
        return NULL;
    }

    map->keyType = keyType;
    map->keyDeepCopyMode = true;
    return map;
}


T_MAP* clone_map(const T_MAP* map) {
    if (map == NULL) return NULL;

    T_MAP* cloned = new_map(map->keyType, hashTable_size(map->content));
    if (cloned == NULL) return NULL;

    cloned->keyDeepCopyMode = map->keyDeepCopyMode;
    cloned->valueDeepCopyMode = map->valueDeepCopyMode;

    for (hashIter_t i = hashIter_begin(map->content); hashIter_hasNext(i); hashIter_next(i)) {
        const mapEntry_t* entry = hashIter_get(i);

        if (!map_add(cloned, entry->key, entry->value, entry->valueType, NULL)) {
            hashIter_stop(i);
            delete_map(cloned);
            return NULL;
        }
    }

    return cloned;
}


void delete_map(T_MAP* map) {
    if (map == NULL) return;

    map_clear(map);
    delete_hashTable(map->content);
    free(map);
}


int32_t compare_map(const T_MAP* map1, const T_MAP* map2) {
    if (map1 == NULL || map2 == NULL)
        return compare_pointer(map1, map2);

    int32_t diff = (int32_t) map1->keyType - (int32_t) map2->keyType;
    if (diff != 0) return diff;

    size_t size1 = hashTable_size(map1->content);
    size_t size2 = hashTable_size(map2->content);
    if (size1 != size2)
        return (size1 > size2) ? 1 : -1;

    for (hashIter_t i = hashIter_begin(map1->content); hashIter_hasNext(i) && diff == 0; hashIter_next(i)) {
        const mapEntry_t* entry1 = hashIter_get(i);
        const mapEntry_t* entry2 = mapAux_findEntry(map2, entry1->key);

        if (entry2 == NULL)
            diff = 1;
        else if (entry1->valueType != entry2->valueType)
            diff = (int32_t) entry1->valueType - (int32_t) entry2->valueType;
        else
            diff = mapAux_compareValues(entry1->value, entry2->value, entry1->valueType);

        if (diff != 0) hashIter_stop(i);
    }

    return diff;
}


bool map_enableKeyDeepCopyMode(T_MAP* map, bool enabled) {
    if (map == NULL) return false;

    map->keyDeepCopyMode = enabled;
    return true;
}


bool map_enableValueDeepCopyMode(T_MAP* map, bool enabled) {
    if (map == NULL) return false;

    map->valueDeepCopyMode = enabled;
    return true;
}


void map_clear(T_MAP* map) {
    if (map == NULL) return;

    // The table doesn't own the entries, so they are deleted here
    for (hashIter_t i = hashIter_begin(map->content); hashIter_hasNext(i); hashIter_next(i))
        delete_mapEntry(hashIter_get(i));

    hashTable_clear(map->content);
}


size_t map_size(const T_MAP* map) {
    return (map == NULL) ? 0 : hashTable_size(map->content);
}


type_t map_keyType(const T_MAP* map) {
    return (map == NULL) ? TYPE_ARBITRARY : map->keyType;
}


type_t map_valueType(const T_MAP* map, const __ptr_t key) {
    const mapEntry_t* entry = mapAux_findEntry(map, key);
    return (entry == NULL) ? TYPE_ARBITRARY : entry->valueType;
}


bool map_add(T_MAP* map, __ptr_t key, __ptr_t value, type_t valueType, __ptr_t* oldValue) {
    if (map == NULL || key == NULL) return false;

    mapEntry_t* entry = mapAux_findEntry(map, key);

    if (entry == NULL) {
        entry = create_mapEntry(map, key, value, valueType);
        if (entry == NULL) return false;

        if (!hashTable_add(map->content, entry)) {
            delete_mapEntry(entry);
            return false;
        }

        if (oldValue != NULL) *oldValue = NULL;
        return true;
    }

    // Existing key: its value is replaced
    bool deepCopied;
    if (!mapAux_cloneIfNeeded(&value, valueType, map->valueDeepCopyMode, &deepCopied))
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


__ptr_t map_get(const T_MAP* map, const __ptr_t key) {
    const mapEntry_t* entry = mapAux_findEntry(map, key);
    return (entry == NULL) ? NULL : entry->value;
}


bool map_remove(T_MAP* map, const __ptr_t key, __ptr_t* removed) {
    if (map == NULL || key == NULL) return false;

    mapEntry_t probe = { .key = (__ptr_t) key, .keyType = map->keyType };
    mapEntry_t* entry = hashTable_remove(map->content, &probe, false);
    if (entry == NULL) return false;

    // The value's ownership passes to the caller
    if (removed != NULL) {
        *removed = entry->value;
        entry->valueDeepCopied = false;
    }

    delete_mapEntry(entry);
    return true;
}


bool map_contains(const T_MAP* map, const __ptr_t key) {
    return mapAux_findEntry(map, key) != NULL;
}


mapIter_t mapIter_begin(const T_MAP* associated) {
    return (associated == NULL) ? NULL : (mapIter_t) hashIter_begin(associated->content);
}


void mapIter_stop(mapIter_t iter) {
    hashIter_stop((hashIter_t) iter);
}


bool mapIter_next(mapIter_t iter) {
    return hashIter_next((hashIter_t) iter);
}


bool mapIter_hasNext(const mapIter_t iter) {
    return hashIter_hasNext((const hashIter_t) iter);
}


const __ptr_t mapIter_getKey(const mapIter_t iter) {
    const mapEntry_t* entry = mapAux_iterEntry(iter);
    return (entry == NULL) ? NULL : entry->key;
}


__ptr_t mapIter_getValue(const mapIter_t iter) {
    const mapEntry_t* entry = mapAux_iterEntry(iter);
    return (entry == NULL) ? NULL : entry->value;
}


type_t mapIter_getValueType(const mapIter_t iter) {
    const mapEntry_t* entry = mapAux_iterEntry(iter);
    return (entry == NULL) ? TYPE_ARBITRARY : entry->valueType;
}
