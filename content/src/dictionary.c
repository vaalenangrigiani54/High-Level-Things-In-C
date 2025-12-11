#include <dataStructures/dictionary.h>
#include <comparators.h>
#define MAX_LOAD_FACTOR 0.8

typedef struct __dictNode__ {
    __ptr_t key;
    __ptr_t value;
    struct __dictNode__* next;
    bool keyDeepCopied;
    bool valueDeepCopied;
} dictNode_t;

struct __dict__ {
    dictNode_t** hashTable;
    size_t size;
    size_t capacity;
    dictNode_t* iter_node;
    size_t iter_pos_hashTable;
    type_t keyType;
    type_t valueType;
    bool keyDeepCopyMode;
    bool valueDeepCopyMode;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


static void dictAux_deleteKey(dictNode_t* node, T_FUNC_DELETE delete) {
    if (delete != NULL && node->keyDeepCopied)
        delete(node->key);
}


static void dictAux_deleteValue(dictNode_t* node, T_FUNC_DELETE delete) {
    if (node->value != NULL && delete != NULL && node->valueDeepCopied)
        delete(node->value);
}


static dictNode_t* dictAux_createNode(__ptr_t key, __ptr_t value, T_FUNC_CLONE cloneKey, T_FUNC_CLONE cloneValue, T_FUNC_DELETE deleteKey, bool keyDeepCopyMode, bool valueDeepCopyMode) {
    dictNode_t* node = malloc(sizeof(dictNode_t));
    if (node == NULL) return NULL;

    if (cloneKey != NULL && keyDeepCopyMode) {
        node->key = clonekey(key);
        if (node->key == NULL) {
            free(node);
            return NULL;
        }

        node->keyDeepCopied = true;
    } else {
        node->key = key;
        node->keyDeepCopied = false;
    }

    if (value != NULL && cloneValue != NULL && valueDeepCopyMode) {
        node->value = cloneValue(value);
        if (node->value == NULL) {
            dictAux_deleteKey(node, deleteKey);
            free(node);
            return NULL;
        }

        node->valueDeepCopied = true;
    } else {
        node->value = value;
        node->valueDeepCopied = false;
    }
    
    node->next = NULL;
    return node;
}


static dictNode_t** dictAux_getNodePtrInTable(dictNode_t** hashTable, size_t capacity, const __ptr_t key, T_FUNC_COMPARE cmp, T_FUNC_HASH hash, dictNode_t** prev, size_t* pos_hashTable) {
    size_t pos = hash(key) % capacity;
    dictNode_t** nodePtr = hashTable + pos;

    if (prev != NULL) *prev = NULL;
    if (pos_hashTable != NULL) *pos_hashTable = pos;

    while (*nodePtr != NULL && cmp((*nodePtr)->key, key) != 0) {
        if (prev != NULL) *prev = nodePtr;
        nodePtr = &(*nodePtr)->next;
    }

    return nodePtr;
}


static bool dictAux_rehash(T_DICTIONARY* dict, size_t newCapacity) {
    dictNode_t** newTable = calloc(newCapacity, sizeof(dictNode_t*));
    if (newTable == NULL) return false;

    T_FUNC_HASH hash = type_getHashFunction(dict->keyType);

    for (size_t i = 0; i < dict->capacity; i++) {
        dictNode_t* node = dict->hashTable[i];

        while (node != NULL) {
            dict->hashTable[i] = dict->hashTable[i]->next;
            node->next = NULL;

            dictNode_t** nodePtr = dictAux_getNodePtrInTable(newTable, newCapacity, node->key, compare_pointer, hash, NULL, NULL);
            *nodePtr = node;
            
            node = dict->hashTable[i];
        }
    }

    free(dict->hashTable);
    dict->hashTable = newTable;
    dict->capacity = newCapacity;
    return true;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_DICTIONARY* new_dict(type_t keyType, type_t valueType, size_t initialCapacity) {
    if (
        (type_getCloneFunction(keyType) != NULL && type_getDeleteFunction(keyType) == NULL) ||
        type_getCompareFunction(keyType) == NULL ||
        type_getHashFunction(keyType) == NULL
    ) return NULL;

    if (initialCapacity < 4) initialCapacity = 4;

    T_DICTIONARY* dict = calloc(1, sizeof(T_DICTIONARY));
    if (dict == NULL) return NULL;

    dict->hashTable = calloc(initialCapacity, sizeof(dictNode_t*));
    if (dict->hashTable == NULL) {
        free(dict);
        return NULL;
    }

    dict->capacity = initialCapacity;
    dict->keyType = keyType;
    dict->valueType = valueType;
    dict->keyDeepCopyMode = true;
    return dict;
}


T_DICTIONARY* clone_dict(const T_DICTIONARY* dict) {
    if (dict == NULL) return NULL;

    T_DICTIONARY* cloned = new_dict(dict->keyType, dict->valueType, dict->capacity);
    if (cloned == NULL) return NULL;

    T_FUNC_CLONE cloneKey = type_getCloneFunction(dict->keyType);
    T_FUNC_CLONE cloneValue = type_getCloneFunction(dict->valueType);
    T_FUNC_DELETE deleteKey = type_getDeleteFunction(dict->keyType);

    for (size_t i = 0; i < dict->capacity; i++) {
        dictNode_t* node = dict->hashTable[i];
        dictNode_t** nodePtr = cloned->hashTable + i;

        while (node != NULL) {
            *nodePtr = dictAux_createNode(node->key, node->value, cloneKey, cloneValue, deleteKey, dict->keyDeepCopyMode, dict->valueDeepCopyMode);
            if (*nodePtr == NULL) {
                delete_dict(cloned);
                return NULL;
            }

            nodePtr = &(*nodePtr)->next;
            node = node->next;
        }
    }
    
    return cloned;
}


void delete_dict(T_DICTIONARY* dict) {
    if (dict == NULL) return;

    dict_clear(dict);
    free(dict->hashTable);
    free(dict);
}


int32_t compare_dict(const T_DICTIONARY* dict1, const T_DICTIONARY* dict2) {
    if (dict1 == NULL || dict2 == NULL)
        return compare_pointer(dict1, dict2);

    int32_t diff = (int32_t) (dict1->keyType - dict2->keyType);
    if (diff != 0) return diff;

    diff = (int32_t) (dict1->valueType - dict2->valueType);
    if (diff != 0) return diff;

    diff = (int32_t) (dict1->size - dict2->size);
    if (diff != 0) return diff;

    T_FUNC_COMPARE cmpKey = type_getCompareFunction(dict1->keyType);
    T_FUNC_COMPARE cmpValue = type_getCompareFunction(dict1->valueType);
    T_FUNC_HASH hash = type_getHashFunction(dict1->keyType);

    for (size_t i = 0; i < dict1->capacity; i++) {
        dictNode_t* node1 = dict1->hashTable[i];

        while (node1 != NULL) {
            dictNode_t* node2 = *dictAux_getNodePtrInTable(dict1->hashTable, dict1->capacity, node1->key, cmpKey, hash, NULL, NULL);
            if (node2 == NULL) return 1;

            diff = cmpValue(node1->value, node2->value);
            if (diff != 0) return diff;

            node1 = node1->next;
        }
    }

    return 0;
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

    T_FUNC_DELETE deleteKey = type_getDeleteFunction(dict->keyType);
    T_FUNC_DELETE deleteValue = type_getDeleteFunction(dict->valueType);

    for (size_t i = 0; i < dict->capacity; i++) {
        dictNode_t* node = dict->hashTable[i];

        while (node != NULL) {
            dictNode_t* nodeAux = node;
            node = node->next;
            
            dictAux_deleteKey(nodeAux, deleteKey);
            dictAux_deleteValue(nodeAux, deleteValue);
            free(nodeAux);
        }
    }

    dict->size = 0;
}


size_t dict_size(const T_DICTIONARY* dict) {
    return (dict == NULL) ? 0 : dict->size;
}


type_t dict_keyType(const T_DICTIONARY* dict) {
    return (dict == NULL) ? TYPE_ARBITRARY : dict->keyType;
}


type_t dict_valueType(const T_DICTIONARY* dict) {
    return (dict == NULL) ? TYPE_ARBITRARY : dict->valueType;
}


bool dict_add(T_DICTIONARY* dict, __ptr_t key, __ptr_t value, __ptr_t* oldValue) {
    if (dict == NULL || key == NULL) return false;
    
    T_FUNC_COMPARE cmp = type_getCompareFunction(dict->keyType);
    T_FUNC_HASH hash = type_getHashFunction(dict->keyType);

    dictNode_t** nodePtr = dictAux_getNodePtrInTable(dict->hashTable, dict->capacity, key, cmp, hash, NULL, NULL);
    T_FUNC_DELETE deleteValue = type_getDeleteFunction(dict->valueType);

    if (*nodePtr != NULL) {
        if (oldValue == NULL)
            dictAux_deleteValue(*nodePtr, deleteValue);
        else
            *oldValue = (*nodePtr)->value;
        
        return true;
    }

    if ((double) dict->size + 1 / (double) dict->capacity > MAX_LOAD_FACTOR) {
        if (!dictAux_rehash(dict, dict->capacity * 1.62))
            return false;
    }

    T_FUNC_CLONE cloneKey = type_getCloneFunction(dict->keyType);
    T_FUNC_CLONE cloneValue = type_getCloneFunction(dict->valueType);
    T_FUNC_DELETE deleteKey = type_getDeleteFunction(dict->keyType);

    *nodePtr = dictAux_createNode(key, value, cloneKey, cloneValue, deleteKey, dict->keyDeepCopyMode, dict->valueDeepCopyMode);
    if (*nodePtr == NULL) return false;

    if (oldValue != NULL) *oldValue = NULL;
    dict->size++;
    return true;
}


__ptr_t dict_get(const T_DICTIONARY* dict, const __ptr_t key) {
    if (dict == NULL || key == NULL) return NULL;

    T_FUNC_COMPARE cmp = type_getCompareFunction(dict->keyType);
    T_FUNC_HASH hash = type_getHashFunction(dict->keyType);

    dictNode_t* node = *dictAux_getNodePtrInTable(dict->hashTable, dict->capacity, key, cmp, hash, NULL, NULL);
    return (node == NULL) ? NULL : node->value;
}


bool dict_remove(T_DICTIONARY* dict, __ptr_t key, __ptr_t* removed) {
    if (dict == NULL || key == NULL) return false;

    T_FUNC_COMPARE cmp = type_getCompareFunction(dict->keyType);
    T_FUNC_HASH hash = type_getHashFunction(dict->keyType);

    size_t pos;
    dictNode_t* prev;
    dictNode_t* node = *dictAux_getNodePtrInTable(dict->hashTable, dict->capacity, key, cmp, hash, &prev, &pos);
    if (node == NULL) return false;

    if (prev == NULL)
        dict->hashTable[pos] = node->next;
    else
        prev->next = node->next;
    
    if (removed == NULL)
        dictAux_deleteValue(node, type_getDeleteFunction(dict->valueType));
    else
        *removed = node->value;
    
    dictAux_deleteKey(node, type_getDeleteFunction(dict->keyType));
    free(node);
    dict->size--;
    return true;
}


bool dict_contains(const T_DICTIONARY* dict, const __ptr_t key) {
    if (dict == NULL || key == NULL) return NULL;

    T_FUNC_COMPARE cmp = type_getCompareFunction(dict->keyType);
    T_FUNC_HASH hash = type_getHashFunction(dict->keyType);

    dictNode_t* node = *dictAux_getNodePtrInTable(dict->hashTable, dict->capacity, key, cmp, hash, NULL, NULL);
    return node != NULL;
}


dictIterator_t dictIter_begin(T_DICTIONARY* associated) {
    if (associated == NULL) return NULL;

    size_t pos = 0;
    associated->iter_node = associated->hashTable[0];

    while (pos < associated->capacity && associated->iter_node == NULL)
        associated->iter_node = associated->hashTable[++pos];
    
    associated->iter_pos_hashTable = pos;
    return (dictIterator_t) &associated;
}


bool dictIter_next(dictIterator_t iter) {
    if (!dictIter_hasNext(iter)) return false;

    T_DICTIONARY* dict = (T_DICTIONARY*) iter;
    size_t pos = dict->iter_pos_hashTable;
    dict->iter_node = dict->iter_node->next;

    while (pos < dict->capacity && dict->iter_node == NULL)
        dict->iter_node = dict->hashTable[++pos];

    dict->iter_pos_hashTable = pos;
    return true;
}


bool dictIter_hasNext(const dictIterator_t iter) {
    T_DICTIONARY* dict = (T_DICTIONARY*) iter;
    return (dict != NULL && dict->iter_node != NULL);
}


const __ptr_t dictIter_getKey(const dictIterator_t iter) {
    if (!dictIter_hasNext(iter)) return NULL;

    T_DICTIONARY* dict = (T_DICTIONARY*) iter;
    return dict->iter_node->key;
}


__ptr_t dictIter_getValue(const dictIterator_t iter) {
    if (!dictIter_hasNext(iter)) return NULL;

    T_DICTIONARY* dict = (T_DICTIONARY*) iter;
    return dict->iter_node->value;
}