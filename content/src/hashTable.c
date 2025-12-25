#include <dataStructures/hashTable.h>
#define HASH_TREE_HEIGHT 3
#define HASH_CAPACITY_PER_LEVEL 8
#define HASH_MAX_LOAD_FACTOR 0.75


typedef struct __hashTableLastLevel__ {
    struct __hashTableLastLevel__* prev;
    struct __hashTableLastLevel__* next;
    __ptr_t elements[HASH_CAPACITY_PER_LEVEL];
    bool removedFlag[HASH_CAPACITY_PER_LEVEL];
    bool deepCopied[HASH_CAPACITY_PER_LEVEL];
} hashTableLeafNode_t;

typedef struct __hashTableLevel__ {
    struct __hashTableLevel__* subLevels[HASH_CAPACITY_PER_LEVEL];
} hashTableLevel_t;

struct __hashTableIter__ {
    hashTableLeafNode_t* node;
    size_t nodePos;
    size_t globalPos;
    size_t* tableSizePtr;
};

struct __hashTable__ {
    hashTableLevel_t** root;
    size_t rootCapacity;
    size_t totalCapacity;
    size_t leafNodeCount;
    size_t size;
    hashIter_t iter;
    T_FUNC_DELETE deleteElement;
    T_FUNC_COMPARE cmpElement;
    T_FUNC_HASH hashElement;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


static size_t hashTableAux_adjustTotalCapacityAndGetLeavesNeeded(size_t* initialCapacity) {
    if (*initialCapacity < HASH_CAPACITY_PER_LEVEL)
        *initialCapacity = HASH_CAPACITY_PER_LEVEL;
    else if (*initialCapacity > 16777216)
        *initialCapacity = 16777216;

    *initialCapacity = (*initialCapacity << 2) / 3;
    if (*initialCapacity % HASH_CAPACITY_PER_LEVEL != 0)
        *initialCapacity = HASH_CAPACITY_PER_LEVEL * (*initialCapacity / HASH_CAPACITY_PER_LEVEL + 1);

    return *initialCapacity / HASH_CAPACITY_PER_LEVEL;
}


static void hashTableAux_getPathFromGlobalIndex(size_t idx, size_t* path, bool onlyLeafPath) {
    for (size_t i = HASH_TREE_HEIGHT - onlyLeafPath; i > 1; i--) {
        path[i-1] = idx % HASH_CAPACITY_PER_LEVEL;
        idx /= HASH_CAPACITY_PER_LEVEL;
    }

    path[0] = idx;
}


static hashTableLeafNode_t* hashTableAux_getLocationFromGlobalIndex(const T_HASH_TABLE* table, size_t idx, size_t* nodePos) {
    size_t path[HASH_TREE_HEIGHT];
    hashTableAux_getPathFromGlobalIndex(idx, path, false);

    hashTableLevel_t* level = table->root[path[0]];
    for (size_t i = 1; i < HASH_TREE_HEIGHT - 1; i++)
        level = level->subLevels[path[i]];

    *nodePos = path[HASH_TREE_HEIGHT - 1];
    return (hashTableLeafNode_t*) level;
}


static bool hashTableAux_ensureLeafPathNoRoot(T_HASH_TABLE* table, size_t path[HASH_TREE_HEIGHT - 1]) {
    hashTableLevel_t* node = table->root[path[0]];

    if (node == NULL) {
        node = calloc(1, sizeof(hashTableLevel_t));
        if (node == NULL)
            return false;

        table->root[path[0]] = node;
    }

    for (size_t level = 1; level < HASH_TREE_HEIGHT - 1; level++) {
        size_t i = path[level];

        if (!node->subLevels[i]) {
            node->subLevels[i] = calloc(1, sizeof(hashTableLevel_t));
            if (node->subLevels[i] == NULL)
                return false;
        }

        node = node->subLevels[i];
    }

    size_t leafPos = path[HASH_TREE_HEIGHT - 1];
    if (node->subLevels[leafPos] == NULL) {
        node->subLevels[leafPos] = calloc(1, sizeof(hashTableLeafNode_t));
        if (node->subLevels[leafPos] == NULL)
            return false;
    }

    return true;
}


static bool hashTableAux_addLeavesInRoot(T_HASH_TABLE* table, size_t leavesAmount) {
    if (leavesAmount == 0)
        return true;
    
    size_t firstLeafIdx = table->leafNodeCount;
    size_t lastLeafIdx = table->leafNodeCount + leavesAmount - 1;
    size_t path[HASH_TREE_HEIGHT - 1];
    size_t lastPos[HASH_TREE_HEIGHT - 1];
    hashTableAux_getPathFromGlobalIndex(firstLeafIdx, path, true);
    hashTableAux_getPathFromGlobalIndex(lastLeafIdx, lastPos, true);
    
    size_t requiredRootCapacity = lastPos[0] + 1;
    if (requiredRootCapacity > table->rootCapacity) {
        hashTableLevel_t** rootAux = realloc(table->root, requiredRootCapacity * 2);
        if (rootAux == NULL)
            return false;

        table->root = rootAux;
        table->rootCapacity = requiredRootCapacity * 2;
    }

    for (size_t i = firstLeafIdx; i <= lastLeafIdx; i++) {
        if (!hashTableAux_ensureLeafPathNoRoot(table, path))
            return false;

        // Incrementing leaf path
        for (size_t h = HASH_TREE_HEIGHT - 1; h > 0; h--) {
            size_t capacity = (h == 1) ? table->rootCapacity + 1 : HASH_CAPACITY_PER_LEVEL;
            if (++path[h-1] < capacity)
                break;
            path[h-1] = 0;
        }

        table->leafNodeCount++;
    }

    return true;
}


static void hashTableAux_deleteTreeRecursively(hashTableLevel_t* level, size_t currentLevel, T_FUNC_DELETE deleteElement) {
    hashTableLeafNode_t* leafNode = (hashTableLeafNode_t*) level;
    
    for (size_t i = 0; i < HASH_CAPACITY_PER_LEVEL; i++) {
        if (currentLevel > HASH_TREE_HEIGHT) {
            if (leafNode->elements[i] != NULL && deleteElement != NULL && leafNode->deepCopied[i])
                deleteElement(leafNode->elements[i]);
        } else
            hashTableAux_deleteTreeRecursively(level, currentLevel + 1, deleteElement);
    }

    free(level);
}


static hashTableLeafNode_t* hashTableAux_nextOrPreviousLocation(hashTableLeafNode_t* currentNode, size_t* nodePos, bool forward) {
    if (forward) {
        if (*nodePos >= HASH_CAPACITY_PER_LEVEL - 1) {
            currentNode = currentNode->next;
            *nodePos = 0;
        } else
            (*nodePos)++;
    } else {
        if (*nodePos == 0) {
            currentNode = currentNode->prev;
            *nodePos = HASH_CAPACITY_PER_LEVEL - 1;
        } else
            (*nodePos)--;
    }

    return currentNode;
}


static hashTableLeafNode_t* hashTableAux_findClosestFreeLocation(const T_HASH_TABLE* table, __ptr_t element, size_t* nodePos) {
    size_t posLeft;
    hashTableLeafNode_t* nodeLeft = hashTableAux_getLocationFromGlobalIndex(table, table->hashElement(element) % table->totalCapacity, &posLeft);
    size_t posRight = posLeft;
    hashTableLeafNode_t* nodeRight = nodeLeft;
    bool found = false;

    while (!found) {
        if (nodeLeft->elements[posLeft] == NULL)
            found = true;
        else if (nodeRight->elements[posRight] == NULL) {
            nodeLeft = nodeRight;
            posLeft = posRight;
            found = true;
        }

        if (!found) {
            nodeLeft = hashTableAux_nextOrPreviousLocation(nodeLeft, &posLeft, false);
            nodeRight = hashTableAux_nextOrPreviousLocation(nodeRight, &posRight, true);
        }
    }

    *nodePos = posLeft;
    return nodeLeft;
}


static hashTableLeafNode_t* hashTableAux_findElement(const T_HASH_TABLE* table, __ptr_t element, size_t* nodePos) {
    size_t posLeft;
    hashTableLeafNode_t* nodeLeft = hashTableAux_getLocationFromGlobalIndex(table, table->hashElement(element) % table->totalCapacity, &posLeft);
    size_t posRight = posLeft;
    hashTableLeafNode_t* nodeRight = nodeLeft;
    bool leftFinished = false, rightFinished = false;

    while (!leftFinished || !rightFinished) {
        if (nodeLeft->elements[posLeft] == NULL) {
            if (!nodeLeft->removedFlag[posLeft])
                leftFinished = true;
        } else if (table->cmpElement(nodeLeft->elements[posLeft], element) == 0) {
            if (nodePos != NULL) *nodePos = posLeft;
            return nodeLeft;
        }

        if (nodeRight->elements[posRight] == NULL) {
            if (!nodeRight->removedFlag[posRight])
                rightFinished = true;
        } else if (table->cmpElement(nodeRight->elements[posRight], element) == 0) {
            if (nodePos != NULL) *nodePos = posRight;
            return nodeRight;
        }

        if (!leftFinished)
            nodeLeft = hashTableAux_nextOrPreviousLocation(nodeLeft, &posLeft, false);

        if (!rightFinished)
            nodeRight = hashTableAux_nextOrPreviousLocation(nodeRight, &posRight, true);
    };

    return NULL;
}


static void hashTableAux_removeElements(T_HASH_TABLE* table, __ptr_t* elements, bool* deepCopied) {
    size_t nodePos, remainingLeaves = table->leafNodeCount;
    hashTableLeafNode_t* node = hashTableAux_getLocationFromGlobalIndex(table, 0, &nodePos);

    while (remainingLeaves > 0) {
        __ptr_t elem = node->elements[nodePos];
        bool deepCopiedFlag = node->deepCopied[nodePos];
        node->removedFlag[nodePos] = false;

        if (elem != NULL) {
            if (elements == NULL || deepCopied == NULL) {
                if (table->deleteElement != NULL && deepCopiedFlag)
                    table->deleteElement(elem);
            } else {
                elements[table->size - 1] = elem;
                deepCopied[table->size - 1] = deepCopiedFlag;
            }

            node->elements[nodePos] = NULL;
            node->deepCopied[nodePos] = false;
        }

        nodePos++;
        if (nodePos >= HASH_CAPACITY_PER_LEVEL) {
            node = node->next;
            nodePos = 0;
            remainingLeaves--;
        }
    }

    table->size = 0;
}


static bool hashTableAux_rehash(T_HASH_TABLE* table) {
    if (!hashTableAux_addLeavesInRoot(table, table->leafNodeCount))
        return false;
    
    size_t size = table->size;
    __ptr_t elements[size];
    bool deepCopied[size];
    hashTableAux_removeElements(table, elements, deepCopied);

    table->totalCapacity *= 2;
    size_t pos;
    hashTableLeafNode_t* node;

    for (size_t i = 0; i < size; i++) {
        __ptr_t element = elements[i];
        bool deepCopiedFlag = deepCopied[i];
        node = hashTableAux_findClosestFreeLocation(table, element, &pos);

        node->elements[pos] = element;
        node->removedFlag[pos] = false;
        node->deepCopied[pos] = deepCopiedFlag;
    }

    table->size = size;
    return true;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_HASH_TABLE* new_hashTable(size_t initialCapacity, T_FUNC_DELETE deleteElement, T_FUNC_COMPARE cmpElement, T_FUNC_HASH hashElement) {
    if (cmpElement == NULL || hashElement == NULL) return NULL;

    T_HASH_TABLE* table = calloc(1, sizeof(T_HASH_TABLE));
    if (table == NULL) return NULL;
    
    table->iter = calloc(1, sizeof(struct __hashTableIter__));
    if (table->iter == NULL) {
        free(table);
        return NULL;
    }

    table->rootCapacity = HASH_CAPACITY_PER_LEVEL;
    table->root = calloc(table->rootCapacity, sizeof(hashTableLevel_t*));
    if (table->root == NULL) {
        free(table->iter);
        free(table);
        return NULL;
    }

    table->totalCapacity = initialCapacity;
    size_t leaves_needed = hashTableAux_adjustTotalCapacityAndGetLeavesNeeded(&table->totalCapacity);

    if (!hashTableAux_addLeavesInRoot(table, leaves_needed)) {
        delete_hashTable(table);
        return NULL;
    }

    table->deleteElement = deleteElement;
    table->cmpElement = cmpElement;
    table->hashElement = hashElement;
    return table;
}


void delete_hashTable(T_HASH_TABLE* table) {
    if (table == NULL) return;

    for (size_t i = 0; i < table->rootCapacity && table->root[i] != NULL; i++)
        hashTableAux_deleteTreeRecursively(table->root[i], 2, table->deleteElement);

    free(table->root);
    free(table->iter);
    free(table);
}


size_t hashTable_size(const T_HASH_TABLE* table) {
    return (table == NULL) ? 0 : table->size;
}


bool hashTable_add(T_HASH_TABLE* table, __ptr_t element) {
    return hashTable_addCopy(table, element, NULL);
}


bool hashTable_addCopy(T_HASH_TABLE* table, __ptr_t element, T_FUNC_CLONE copyElement) {
    if (table == NULL || element == NULL) return false;

    if (hashTableAux_findElement(table, element, NULL)) return true;

    if ((double) (table->size + 1) / (double) table->totalCapacity > HASH_MAX_LOAD_FACTOR) {
        if (!hashTableAux_rehash(table))
            return false;
    }

    size_t nodePos;
    hashTableLeafNode_t* node = hashTableAux_findClosestFreeLocation(table, element, &nodePos);

    if (copyElement != NULL) {
        element = copyElement(element);
        if (element == NULL) return false;

        node->deepCopied[nodePos] = true;
    }

    node->elements[nodePos] = element;
    node->removedFlag[nodePos] = false;

    table->size++;
    return true;
}


__ptr_t hashTable_get(const T_HASH_TABLE* table, __ptr_t element) {
    if (table == NULL || element == NULL) return NULL;

    size_t nodePos;
    hashTableLeafNode_t* node = hashTableAux_findElement(table, element, &nodePos);

    return (node == NULL) ? NULL : node->elements[nodePos];
}


__ptr_t hashTable_getRandom(const T_HASH_TABLE* table) {
    if (table == NULL || table->size == 0) return NULL;

    size_t posLeft;
    hashTableLeafNode_t* nodeLeft = hashTableAux_getLocationFromGlobalIndex(table, (size_t) rand() % table->totalCapacity, &posLeft);
    size_t posRight = posLeft;
    hashTableLeafNode_t* nodeRight = nodeLeft;
    bool found = false;

    while (!found) {
        if (nodeLeft->elements[posLeft] != NULL)
            found = true;
        else if (nodeRight->elements[posRight] != NULL) {
            nodeLeft = nodeRight;
            posLeft = posRight;
            found = true;
        }

        if (!found) {
            nodeLeft = hashTableAux_nextOrPreviousLocation(nodeLeft, &posLeft, false);
            nodeRight = hashTableAux_nextOrPreviousLocation(nodeRight, &posRight, true);
        }
    }

    return nodeLeft->elements[posLeft];
}


bool hashTable_contains(const T_HASH_TABLE* table, __ptr_t element) {
    return hashTable_get(table, element) != NULL;
}


__ptr_t hashTable_remove(T_HASH_TABLE* table, __ptr_t element, bool deleteOriginalElement) {
    if (table == NULL || element == NULL) return NULL;

    size_t nodePos;
    hashTableLeafNode_t* node = hashTableAux_findElement(table, element, &nodePos);

    if (node == NULL) return NULL;
    
    __ptr_t removed = node->elements[nodePos];
    if (deleteOriginalElement && table->deleteElement != NULL && node->deepCopied[nodePos])
        table->deleteElement(removed);

    node->elements[nodePos] = NULL;
    node->removedFlag[nodePos] = true;
    node->deepCopied[nodePos] = false;
    table->size--;
    return removed;
}


hashIter_t hashIter_begin(const T_HASH_TABLE* associated) {
    if (associated == NULL || associated->size == 0) return NULL;

    size_t nodePos;
    hashTableLeafNode_t* node = hashTableAux_getLocationFromGlobalIndex(associated, 0, &nodePos);
    
    while (node->elements[nodePos] == NULL)
        node = hashTableAux_nextOrPreviousLocation(node, &nodePos, true);

    associated->iter->node = node;
    associated->iter->nodePos = nodePos;
    associated->iter->globalPos = 0;
    return associated->iter;
}


void hashIter_stop(hashIter_t iter) {
    if (iter != NULL) {
        iter->node == NULL;
        iter->nodePos = 0;
        iter->globalPos = 0;
    }
}


bool hashIter_next(hashIter_t iter) {
    if (!hashIter_hasNext(iter)) return false;

    do {
        iter->node = hashTableAux_nextOrPreviousLocation(iter->node, &iter->nodePos, true);
    } while (iter->node->elements[iter->nodePos] == NULL);
    
    iter->globalPos++;
    if (iter->globalPos >= *iter->tableSizePtr)
        hashIter_stop(iter);

    return true;
}


bool hashIter_hasNext(const hashIter_t iter) {
    return (iter != NULL && iter->node != NULL);
}


__ptr_t hashIter_get(const hashIter_t iter) {
    return (!hashIter_hasNext(iter)) ? NULL : iter->node->elements[iter->nodePos];
}