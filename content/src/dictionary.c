#include <dataStructures/dictionary.h>
#include <dataStructures/hashTable.h>
#include <comparators.h>

typedef struct __dictAssociation__ {
    __ptr_t key;
    __ptr_t value;
    type_t keyType;
    type_t valueType;
    bool keyDeepCopied;
    bool valueDeepCopied;
} dictAssociation_t;

struct __dict__ {
    T_HASH_TABLE* content;
    type_t keyType;
    bool keyDeepCopyMode;
    bool valueDeepCopyMode;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


// The element is only cloned if the type can be cloned and deleted. Otherwise, it is stored as it is.
static bool dictAux_cloneIfNeeded(__ptr_t* element, type_t type, bool deepCopyMode, bool* deepCopied) {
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


static void dictAux_deleteIfOwned(__ptr_t element, type_t type, bool deepCopied) {
    if (element != NULL && deepCopied)
        type_getDeleteFunction(type)(element);
}


static int32_t dictAux_compareValues(const __ptr_t value1, const __ptr_t value2, type_t valueType) {
    T_FUNC_COMPARE cmp = type_getCompareFunction(valueType);

    if (cmp == NULL || value1 == NULL || value2 == NULL)
        return compare_pointer(value1, value2);

    return cmp(value1, value2);
}



/*===================================================================================================*/
/*-------------------------------------- ASSOCIATION FUNCTIONS --------------------------------------*/
/*===================================================================================================*/


static void delete_dictAssociation(dictAssociation_t* assoc) {
    dictAux_deleteIfOwned(assoc->key, assoc->keyType, assoc->keyDeepCopied);
    dictAux_deleteIfOwned(assoc->value, assoc->valueType, assoc->valueDeepCopied);
    free(assoc);
}


static dictAssociation_t* create_dictAssociation(const T_DICTIONARY* dict, __ptr_t key, __ptr_t value, type_t valueType) {
    dictAssociation_t* assoc = calloc(1, sizeof(dictAssociation_t));
    if (assoc == NULL) return NULL;

    assoc->key = key;
    assoc->keyType = dict->keyType;
    if (!dictAux_cloneIfNeeded(&assoc->key, assoc->keyType, dict->keyDeepCopyMode, &assoc->keyDeepCopied)) {
        free(assoc);
        return NULL;
    }

    assoc->value = value;
    assoc->valueType = valueType;
    if (!dictAux_cloneIfNeeded(&assoc->value, assoc->valueType, dict->valueDeepCopyMode, &assoc->valueDeepCopied)) {
        assoc->value = NULL;
        delete_dictAssociation(assoc);
        return NULL;
    }

    return assoc;
}


// Associations are compared and hashed only by their keys
static int32_t compare_dictAssociation(const __ptr_t assoc1, const __ptr_t assoc2) {
    const dictAssociation_t* a1 = assoc1;
    const dictAssociation_t* a2 = assoc2;
    return type_getCompareFunction(a1->keyType)(a1->key, a2->key);
}


static uint64_t hash_dictAssociation(const __ptr_t assoc) {
    const dictAssociation_t* a = assoc;
    return type_getHashFunction(a->keyType)(a->key);
}


static dictAssociation_t* dictAux_findAssociation(const T_DICTIONARY* dict, const __ptr_t key) {
    if (dict == NULL || key == NULL) return NULL;

    dictAssociation_t probe = { .key = (__ptr_t) key, .keyType = dict->keyType };
    return hashTable_get(dict->content, &probe);
}


static const dictAssociation_t* dictAux_iterAssociation(const dictIter_t iter) {
    return hashIter_get((hashIter_t) iter);
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_DICTIONARY* new_dict(type_t keyType, size_t initialCapacity) {
    if (type_getCompareFunction(keyType) == NULL || type_getHashFunction(keyType) == NULL)
        return NULL;

    T_DICTIONARY* dict = calloc(1, sizeof(T_DICTIONARY));
    if (dict == NULL) return NULL;

    dict->content = new_hashTable(initialCapacity, NULL, compare_dictAssociation, hash_dictAssociation);
    if (dict->content == NULL) {
        free(dict);
        return NULL;
    }

    dict->keyType = keyType;
    dict->keyDeepCopyMode = true;
    return dict;
}


T_DICTIONARY* clone_dict(const T_DICTIONARY* dict) {
    if (dict == NULL) return NULL;

    T_DICTIONARY* cloned = new_dict(dict->keyType, hashTable_size(dict->content));
    if (cloned == NULL) return NULL;

    cloned->keyDeepCopyMode = dict->keyDeepCopyMode;
    cloned->valueDeepCopyMode = dict->valueDeepCopyMode;

    for (hashIter_t i = hashIter_begin(dict->content); hashIter_hasNext(i); hashIter_next(i)) {
        const dictAssociation_t* assoc = hashIter_get(i);

        if (!dict_add(cloned, assoc->key, assoc->value, assoc->valueType, NULL)) {
            hashIter_stop(i);
            delete_dict(cloned);
            return NULL;
        }
    }

    return cloned;
}


void delete_dict(T_DICTIONARY* dict) {
    if (dict == NULL) return;

    dict_clear(dict);
    delete_hashTable(dict->content);
    free(dict);
}


int32_t compare_dict(const T_DICTIONARY* dict1, const T_DICTIONARY* dict2) {
    if (dict1 == NULL || dict2 == NULL)
        return compare_pointer(dict1, dict2);

    int32_t diff = (int32_t) dict1->keyType - (int32_t) dict2->keyType;
    if (diff != 0) return diff;

    size_t size1 = hashTable_size(dict1->content);
    size_t size2 = hashTable_size(dict2->content);
    if (size1 != size2)
        return (size1 > size2) ? 1 : -1;

    for (hashIter_t i = hashIter_begin(dict1->content); hashIter_hasNext(i) && diff == 0; hashIter_next(i)) {
        const dictAssociation_t* assoc1 = hashIter_get(i);
        const dictAssociation_t* assoc2 = dictAux_findAssociation(dict2, assoc1->key);

        if (assoc2 == NULL)
            diff = 1;
        else if (assoc1->valueType != assoc2->valueType)
            diff = (int32_t) assoc1->valueType - (int32_t) assoc2->valueType;
        else
            diff = dictAux_compareValues(assoc1->value, assoc2->value, assoc1->valueType);

        if (diff != 0) hashIter_stop(i);
    }

    return diff;
}


bool dict_enableKeyDeepCopyMode(T_DICTIONARY* dict, bool enabled) {
    if (dict == NULL) return false;

    dict->keyDeepCopyMode = enabled;
    return true;
}


bool dict_enableValueDeepCopyMode(T_DICTIONARY* dict, bool enabled) {
    if (dict == NULL) return false;

    dict->valueDeepCopyMode = enabled;
    return true;
}


void dict_clear(T_DICTIONARY* dict) {
    if (dict == NULL) return;

    // The table doesn't own the associations, so they are deleted here
    for (hashIter_t i = hashIter_begin(dict->content); hashIter_hasNext(i); hashIter_next(i))
        delete_dictAssociation(hashIter_get(i));

    hashTable_clear(dict->content);
}


size_t dict_size(const T_DICTIONARY* dict) {
    return (dict == NULL) ? 0 : hashTable_size(dict->content);
}


type_t dict_keyType(const T_DICTIONARY* dict) {
    return (dict == NULL) ? TYPE_ARBITRARY : dict->keyType;
}


type_t dict_valueType(const T_DICTIONARY* dict, const __ptr_t key) {
    const dictAssociation_t* assoc = dictAux_findAssociation(dict, key);
    return (assoc == NULL) ? TYPE_ARBITRARY : assoc->valueType;
}


bool dict_add(T_DICTIONARY* dict, __ptr_t key, __ptr_t value, type_t valueType, __ptr_t* oldValue) {
    if (dict == NULL || key == NULL) return false;

    dictAssociation_t* assoc = dictAux_findAssociation(dict, key);

    if (assoc == NULL) {
        assoc = create_dictAssociation(dict, key, value, valueType);
        if (assoc == NULL) return false;

        if (!hashTable_add(dict->content, assoc)) {
            delete_dictAssociation(assoc);
            return false;
        }

        if (oldValue != NULL) *oldValue = NULL;
        return true;
    }

    // Existing key: its value is replaced
    bool deepCopied;
    if (!dictAux_cloneIfNeeded(&value, valueType, dict->valueDeepCopyMode, &deepCopied))
        return false;

    if (oldValue != NULL)
        *oldValue = assoc->value;
    else
        dictAux_deleteIfOwned(assoc->value, assoc->valueType, assoc->valueDeepCopied);

    assoc->value = value;
    assoc->valueType = valueType;
    assoc->valueDeepCopied = deepCopied;
    return true;
}


__ptr_t dict_get(const T_DICTIONARY* dict, const __ptr_t key) {
    const dictAssociation_t* assoc = dictAux_findAssociation(dict, key);
    return (assoc == NULL) ? NULL : assoc->value;
}


bool dict_remove(T_DICTIONARY* dict, const __ptr_t key, __ptr_t* removed) {
    if (dict == NULL || key == NULL) return false;

    dictAssociation_t probe = { .key = (__ptr_t) key, .keyType = dict->keyType };
    dictAssociation_t* assoc = hashTable_remove(dict->content, &probe, false);
    if (assoc == NULL) return false;

    // The value's ownership passes to the caller
    if (removed != NULL) {
        *removed = assoc->value;
        assoc->valueDeepCopied = false;
    }

    delete_dictAssociation(assoc);
    return true;
}


bool dict_contains(const T_DICTIONARY* dict, const __ptr_t key) {
    return dictAux_findAssociation(dict, key) != NULL;
}


dictIter_t dictIter_begin(const T_DICTIONARY* associated) {
    return (associated == NULL) ? NULL : (dictIter_t) hashIter_begin(associated->content);
}


void dictIter_stop(dictIter_t iter) {
    hashIter_stop((hashIter_t) iter);
}


bool dictIter_next(dictIter_t iter) {
    return hashIter_next((hashIter_t) iter);
}


bool dictIter_hasNext(const dictIter_t iter) {
    return hashIter_hasNext((const hashIter_t) iter);
}


const __ptr_t dictIter_getKey(const dictIter_t iter) {
    const dictAssociation_t* assoc = dictAux_iterAssociation(iter);
    return (assoc == NULL) ? NULL : assoc->key;
}


__ptr_t dictIter_getValue(const dictIter_t iter) {
    const dictAssociation_t* assoc = dictAux_iterAssociation(iter);
    return (assoc == NULL) ? NULL : assoc->value;
}


type_t dictIter_getValueType(const dictIter_t iter) {
    const dictAssociation_t* assoc = dictAux_iterAssociation(iter);
    return (assoc == NULL) ? TYPE_ARBITRARY : assoc->valueType;
}
