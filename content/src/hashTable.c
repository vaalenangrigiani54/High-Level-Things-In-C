#include <dataStructures/hashTable.h>
#include <string.h>
#define HASH_TREE_HEIGHT 3              // Root -> intermediate levels -> leaves
#define HASH_CAPACITY_PER_LEVEL 8
#define HASH_MAX_LOAD_FACTOR 0.75
#define HASH_MAX_INITIAL_CAPACITY 16777216


typedef struct __hashTableLeafNode__ {
    __ptr_t elements[HASH_CAPACITY_PER_LEVEL];
    bool removedFlag[HASH_CAPACITY_PER_LEVEL];
    bool deepCopied[HASH_CAPACITY_PER_LEVEL];
} hashTableLeafNode_t;

typedef struct __hashTableLevel__ {
    struct __hashTableLevel__* subLevels[HASH_CAPACITY_PER_LEVEL];
} hashTableLevel_t;

typedef struct __hashTableSlot__ {
    hashTableLeafNode_t* leaf;
    size_t pos;
} hashTableSlot_t;

struct __hashTableIter__ {
    const T_HASH_TABLE* table;
    size_t globalIdx;
    size_t visited;
    bool active;
};

struct __hashTable__ {
    hashTableLevel_t** root;
    size_t rootCapacity;
    size_t totalCapacity;
    size_t leafNodeCount;
    size_t size;
    size_t removedCount;
    hashIter_t iter;
    T_FUNC_DELETE deleteElement;
    T_FUNC_COMPARE cmpElement;
    T_FUNC_HASH hashElement;
};


/*===================================================================================================*/
/*----------------------------------------- TREE FUNCTIONS ------------------------------------------*/
/*===================================================================================================*/


static size_t hashTableAux_adjustInitialCapacity(size_t capacity) {
    if (capacity < HASH_CAPACITY_PER_LEVEL)
        capacity = HASH_CAPACITY_PER_LEVEL;
    else if (capacity > HASH_MAX_INITIAL_CAPACITY)
        capacity = HASH_MAX_INITIAL_CAPACITY;

    // Room for 'capacity' elements without exceeding the max load factor (4/3 = 1/0.75)
    capacity = (capacity << 2) / 3;

    // Rounded up to complete leaves
    return HASH_CAPACITY_PER_LEVEL * ((capacity + HASH_CAPACITY_PER_LEVEL - 1) / HASH_CAPACITY_PER_LEVEL);
}


// path[0]: root index | path[1 ... HEIGHT-2]: intermediate levels | path[HEIGHT-1]: position in leaf
static void hashTableAux_getPathFromGlobalIndex(size_t idx, size_t path[HASH_TREE_HEIGHT]) {
    for (size_t i = HASH_TREE_HEIGHT - 1; i > 0; i--) {
        path[i] = idx % HASH_CAPACITY_PER_LEVEL;
        idx /= HASH_CAPACITY_PER_LEVEL;
    }

    path[0] = idx;
}


static hashTableSlot_t hashTableAux_getSlot(const T_HASH_TABLE* table, size_t idx) {
    size_t path[HASH_TREE_HEIGHT];
    hashTableAux_getPathFromGlobalIndex(idx, path);

    hashTableLevel_t* level = table->root[path[0]];
    for (size_t h = 1; h < HASH_TREE_HEIGHT - 1; h++)
        level = level->subLevels[path[h]];

    hashTableSlot_t slot = { (hashTableLeafNode_t*) level, path[HASH_TREE_HEIGHT - 1] };
    return slot;
}


static __ptr_t hashTableAux_elementAt(const T_HASH_TABLE* table, size_t idx) {
    hashTableSlot_t slot = hashTableAux_getSlot(table, idx);
    return slot.leaf->elements[slot.pos];
}


static bool hashTableAux_ensureRootCapacity(T_HASH_TABLE* table, size_t requiredCapacity) {
    if (requiredCapacity <= table->rootCapacity)
        return true;

    size_t newCapacity = requiredCapacity * 2;
    if (!reallocate((__ptr_t*) &table->root, newCapacity * sizeof(hashTableLevel_t*)))
        return false;

    memset(table->root + table->rootCapacity, 0, (newCapacity - table->rootCapacity) * sizeof(hashTableLevel_t*));
    table->rootCapacity = newCapacity;
    return true;
}


static bool hashTableAux_createLeaf(T_HASH_TABLE* table, size_t leafIdx) {
    size_t path[HASH_TREE_HEIGHT];
    hashTableAux_getPathFromGlobalIndex(leafIdx * HASH_CAPACITY_PER_LEVEL, path);

    if (!hashTableAux_ensureRootCapacity(table, path[0] + 1))
        return false;

    // Going down through the intermediate levels, creating the missing ones
    hashTableLevel_t** levelPtr = table->root + path[0];
    for (size_t h = 1; h < HASH_TREE_HEIGHT - 1; h++) {
        if (*levelPtr == NULL) {
            *levelPtr = calloc(1, sizeof(hashTableLevel_t));
            if (*levelPtr == NULL)
                return false;
        }

        levelPtr = (*levelPtr)->subLevels + path[h];
    }

    *levelPtr = calloc(1, sizeof(hashTableLeafNode_t));
    return *levelPtr != NULL;
}


static bool hashTableAux_addLeaves(T_HASH_TABLE* table, size_t leavesAmount) {
    for (size_t i = 0; i < leavesAmount; i++) {
        if (!hashTableAux_createLeaf(table, table->leafNodeCount))
            return false;

        table->leafNodeCount++;
    }

    return true;
}


// Elements must be removed before (only the tree structure is deleted). Root children have depth 1.
static void hashTableAux_deleteLevelRecursively(hashTableLevel_t* level, size_t depth) {
    if (level == NULL) return;

    bool isLeaf = (depth >= HASH_TREE_HEIGHT - 1);
    if (!isLeaf) {
        for (size_t i = 0; i < HASH_CAPACITY_PER_LEVEL; i++)
            hashTableAux_deleteLevelRecursively(level->subLevels[i], depth + 1);
    }

    free(level);
}



/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


static size_t hashTableAux_stepIndex(const T_HASH_TABLE* table, size_t idx, bool forward) {
    return forward ?
        (idx + 1) % table->totalCapacity
        : (idx + table->totalCapacity - 1) % table->totalCapacity;
}


static size_t hashTableAux_homeIndex(const T_HASH_TABLE* table, const __ptr_t element) {
    return table->hashElement(element) % table->totalCapacity;
}


// Searching to both sides from the home index. There is always a free slot (load factor < 1).
static size_t hashTableAux_findFreeIndex(const T_HASH_TABLE* table, const __ptr_t element) {
    size_t left = hashTableAux_homeIndex(table, element);
    size_t right = left;

    while (true) {
        if (hashTableAux_elementAt(table, left) == NULL)
            return left;

        if (hashTableAux_elementAt(table, right) == NULL)
            return right;

        left = hashTableAux_stepIndex(table, left, false);
        right = hashTableAux_stepIndex(table, right, true);
    }
}


// A never used empty slot ends the probe in that direction. Removed slots don't.
static bool hashTableAux_slotMatches(const T_HASH_TABLE* table, size_t idx, const __ptr_t element, bool* endOfProbe) {
    hashTableSlot_t slot = hashTableAux_getSlot(table, idx);
    __ptr_t current = slot.leaf->elements[slot.pos];

    if (current == NULL) {
        *endOfProbe = !slot.leaf->removedFlag[slot.pos];
        return false;
    }

    return table->cmpElement(current, element) == 0;
}


static bool hashTableAux_findElementIndex(const T_HASH_TABLE* table, const __ptr_t element, size_t* idx) {
    size_t left = hashTableAux_homeIndex(table, element);
    size_t right = left;
    bool leftFinished = false, rightFinished = false;

    for (size_t distance = 0; distance <= table->totalCapacity / 2 && (!leftFinished || !rightFinished); distance++) {
        if (!leftFinished && hashTableAux_slotMatches(table, left, element, &leftFinished)) {
            *idx = left;
            return true;
        }

        if (!rightFinished && hashTableAux_slotMatches(table, right, element, &rightFinished)) {
            *idx = right;
            return true;
        }

        left = hashTableAux_stepIndex(table, left, false);
        right = hashTableAux_stepIndex(table, right, true);
    }

    return false;
}


static void hashTableAux_placeElement(T_HASH_TABLE* table, size_t idx, __ptr_t element, bool deepCopied) {
    hashTableSlot_t slot = hashTableAux_getSlot(table, idx);

    if (slot.leaf->removedFlag[slot.pos])
        table->removedCount--;

    slot.leaf->elements[slot.pos] = element;
    slot.leaf->removedFlag[slot.pos] = false;
    slot.leaf->deepCopied[slot.pos] = deepCopied;
    table->size++;
}


// If 'elements' is NULL, the deep copied elements are deleted. Otherwise, all of them are moved there.
static void hashTableAux_takeOutAllElements(T_HASH_TABLE* table, __ptr_t* elements, bool* deepCopied) {
    size_t taken = 0;

    for (size_t idx = 0; idx < table->leafNodeCount * HASH_CAPACITY_PER_LEVEL; idx++) {
        hashTableSlot_t slot = hashTableAux_getSlot(table, idx);
        __ptr_t element = slot.leaf->elements[slot.pos];

        if (element != NULL) {
            if (elements != NULL) {
                elements[taken] = element;
                deepCopied[taken] = slot.leaf->deepCopied[slot.pos];
            } else if (table->deleteElement != NULL && slot.leaf->deepCopied[slot.pos])
                table->deleteElement(element);

            taken++;
        }

        slot.leaf->elements[slot.pos] = NULL;
        slot.leaf->removedFlag[slot.pos] = false;
        slot.leaf->deepCopied[slot.pos] = false;
    }

    table->size = 0;
    table->removedCount = 0;
}


static bool hashTableAux_rehash(T_HASH_TABLE* table, size_t newTotalCapacity) {
    size_t size = table->size;
    __ptr_t* elements = malloc(size * sizeof(__ptr_t));
    bool* deepCopied = malloc(size * sizeof(bool));
    bool success = (size == 0) || (elements != NULL && deepCopied != NULL);

    size_t leavesNeeded = newTotalCapacity / HASH_CAPACITY_PER_LEVEL;
    if (success && leavesNeeded > table->leafNodeCount)
        success = hashTableAux_addLeaves(table, leavesNeeded - table->leafNodeCount);

    if (success) {
        hashTableAux_takeOutAllElements(table, elements, deepCopied);
        table->totalCapacity = newTotalCapacity;

        for (size_t i = 0; i < size; i++) {
            size_t idx = hashTableAux_findFreeIndex(table, elements[i]);
            hashTableAux_placeElement(table, idx, elements[i], deepCopied[i]);
        }
    }

    free(elements);
    free(deepCopied);
    return success;
}


// Removed marks also count as used slots. If most of them are removed marks, cleaning is enough.
static bool hashTableAux_ensureRoomForOneMore(T_HASH_TABLE* table) {
    double capacity = (double) table->totalCapacity;
    double usedSlots = (double) (table->size + table->removedCount + 1);

    if (usedSlots / capacity <= HASH_MAX_LOAD_FACTOR)
        return true;

    bool mustGrow = (double) (table->size + 1) / capacity > HASH_MAX_LOAD_FACTOR / 2;
    return hashTableAux_rehash(table, mustGrow ? table->totalCapacity * 2 : table->totalCapacity);
}


// Forward search (without wrapping). Returns 'totalCapacity' if there are no more elements.
static size_t hashTableAux_findOccupiedFrom(const T_HASH_TABLE* table, size_t idx) {
    while (idx < table->totalCapacity && hashTableAux_elementAt(table, idx) == NULL)
        idx++;

    return idx;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_HASH_TABLE* new_hashTable(size_t initialCapacity, T_FUNC_DELETE deleteElement, T_FUNC_COMPARE cmpElement, T_FUNC_HASH hashElement) {
    if (cmpElement == NULL || hashElement == NULL) return NULL;

    T_HASH_TABLE* table = calloc(1, sizeof(T_HASH_TABLE));
    if (table == NULL) return NULL;

    table->deleteElement = deleteElement;
    table->cmpElement = cmpElement;
    table->hashElement = hashElement;
    table->iter = calloc(1, sizeof(struct __hashTableIter__));
    table->rootCapacity = HASH_CAPACITY_PER_LEVEL;
    table->root = calloc(table->rootCapacity, sizeof(hashTableLevel_t*));
    table->totalCapacity = hashTableAux_adjustInitialCapacity(initialCapacity);

    if (table->iter == NULL || table->root == NULL ||
        !hashTableAux_addLeaves(table, table->totalCapacity / HASH_CAPACITY_PER_LEVEL)
    ) {
        delete_hashTable(table);
        return NULL;
    }

    return table;
}


void delete_hashTable(T_HASH_TABLE* table) {
    if (table == NULL) return;

    if (table->root != NULL) {
        hashTable_clear(table);

        for (size_t i = 0; i < table->rootCapacity; i++)
            hashTableAux_deleteLevelRecursively(table->root[i], 1);
    }

    free(table->root);
    free(table->iter);
    free(table);
}


void hashTable_clear(T_HASH_TABLE* table) {
    if (table == NULL) return;

    hashTableAux_takeOutAllElements(table, NULL, NULL);
    hashIter_stop(table->iter);
}


size_t hashTable_size(const T_HASH_TABLE* table) {
    return (table == NULL) ? 0 : table->size;
}


bool hashTable_add(T_HASH_TABLE* table, __ptr_t element) {
    return hashTable_addCopy(table, element, NULL);
}


bool hashTable_addCopy(T_HASH_TABLE* table, __ptr_t element, T_FUNC_CLONE copyElement) {
    if (table == NULL || element == NULL) return false;

    size_t existingIdx;
    if (hashTableAux_findElementIndex(table, element, &existingIdx)) return true;

    if (!hashTableAux_ensureRoomForOneMore(table)) return false;

    bool deepCopied = (copyElement != NULL);
    if (deepCopied) {
        element = copyElement(element);
        if (element == NULL) return false;
    }

    size_t idx = hashTableAux_findFreeIndex(table, element);
    hashTableAux_placeElement(table, idx, element, deepCopied);
    return true;
}


__ptr_t hashTable_get(const T_HASH_TABLE* table, const __ptr_t element) {
    if (table == NULL || element == NULL) return NULL;

    size_t idx;
    return hashTableAux_findElementIndex(table, element, &idx) ? hashTableAux_elementAt(table, idx) : NULL;
}


__ptr_t hashTable_getRandom(const T_HASH_TABLE* table) {
    if (table == NULL || table->size == 0) return NULL;

    size_t left = (size_t) rand() % table->totalCapacity;
    size_t right = left;

    while (true) {
        __ptr_t element = hashTableAux_elementAt(table, left);
        if (element != NULL) return element;

        element = hashTableAux_elementAt(table, right);
        if (element != NULL) return element;

        left = hashTableAux_stepIndex(table, left, false);
        right = hashTableAux_stepIndex(table, right, true);
    }
}


bool hashTable_contains(const T_HASH_TABLE* table, const __ptr_t element) {
    return hashTable_get(table, element) != NULL;
}


bool hashTable_isDeepCopied(const T_HASH_TABLE* table, const __ptr_t element) {
    if (table == NULL || element == NULL) return false;

    size_t idx;
    if (!hashTableAux_findElementIndex(table, element, &idx)) return false;

    hashTableSlot_t slot = hashTableAux_getSlot(table, idx);
    return slot.leaf->deepCopied[slot.pos];
}


__ptr_t hashTable_remove(T_HASH_TABLE* table, const __ptr_t element, bool deleteOriginalElement) {
    if (table == NULL || element == NULL) return NULL;

    size_t idx;
    if (!hashTableAux_findElementIndex(table, element, &idx)) return NULL;

    hashTableSlot_t slot = hashTableAux_getSlot(table, idx);
    __ptr_t removed = slot.leaf->elements[slot.pos];
    bool deepCopied = slot.leaf->deepCopied[slot.pos];

    slot.leaf->elements[slot.pos] = NULL;
    slot.leaf->removedFlag[slot.pos] = true;
    slot.leaf->deepCopied[slot.pos] = false;
    table->removedCount++;
    table->size--;

    if (deleteOriginalElement && deepCopied && table->deleteElement != NULL) {
        table->deleteElement(removed);
        return NULL;
    }

    return removed;
}


hashIter_t hashIter_begin(const T_HASH_TABLE* associated) {
    if (associated == NULL) return NULL;

    hashIter_t iter = associated->iter;
    iter->table = associated;
    iter->visited = 0;
    iter->active = (associated->size > 0);
    iter->globalIdx = iter->active ? hashTableAux_findOccupiedFrom(associated, 0) : 0;
    return iter;
}


void hashIter_stop(hashIter_t iter) {
    if (iter == NULL) return;

    iter->active = false;
    iter->globalIdx = 0;
    iter->visited = 0;
}


bool hashIter_next(hashIter_t iter) {
    if (!hashIter_hasNext(iter)) return false;

    iter->visited++;
    if (iter->visited >= iter->table->size)
        hashIter_stop(iter);
    else
        iter->globalIdx = hashTableAux_findOccupiedFrom(iter->table, iter->globalIdx + 1);

    return true;
}


bool hashIter_hasNext(const hashIter_t iter) {
    return (iter != NULL && iter->active);
}


__ptr_t hashIter_get(const hashIter_t iter) {
    return (!hashIter_hasNext(iter)) ? NULL : hashTableAux_elementAt(iter->table, iter->globalIdx);
}
