#include <collections/hashTable.h>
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
    HashTableIter* iter;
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


static hashTableSlot_t hashTableAux_getSlot(const T_HASH_TABLE* self, size_t idx) {
    size_t path[HASH_TREE_HEIGHT];
    hashTableAux_getPathFromGlobalIndex(idx, path);

    hashTableLevel_t* level = self->root[path[0]];
    for (size_t h = 1; h < HASH_TREE_HEIGHT - 1; h++)
        level = level->subLevels[path[h]];

    hashTableSlot_t slot = { (hashTableLeafNode_t*) level, path[HASH_TREE_HEIGHT - 1] };
    return slot;
}


static __ptr_t hashTableAux_elementAt(const T_HASH_TABLE* self, size_t idx) {
    hashTableSlot_t slot = hashTableAux_getSlot(self, idx);
    return slot.leaf->elements[slot.pos];
}


static bool hashTableAux_ensureRootCapacity(T_HASH_TABLE* self, size_t requiredCapacity) {
    if (requiredCapacity <= self->rootCapacity)
        return true;

    size_t newCapacity = requiredCapacity * 2;
    if (!reallocate((__ptr_t*) &self->root, newCapacity * sizeof(hashTableLevel_t*)))
        return false;

    memset(self->root + self->rootCapacity, 0, (newCapacity - self->rootCapacity) * sizeof(hashTableLevel_t*));
    self->rootCapacity = newCapacity;
    return true;
}


static bool hashTableAux_createLeaf(T_HASH_TABLE* self, size_t leafIdx) {
    size_t path[HASH_TREE_HEIGHT];
    hashTableAux_getPathFromGlobalIndex(leafIdx * HASH_CAPACITY_PER_LEVEL, path);

    if (!hashTableAux_ensureRootCapacity(self, path[0] + 1))
        return false;

    // Going down through the intermediate levels, creating the missing ones
    hashTableLevel_t** levelPtr = self->root + path[0];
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


static bool hashTableAux_addLeaves(T_HASH_TABLE* self, size_t leavesAmount) {
    for (size_t i = 0; i < leavesAmount; i++) {
        if (!hashTableAux_createLeaf(self, self->leafNodeCount))
            return false;

        self->leafNodeCount++;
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


static size_t hashTableAux_stepIndex(const T_HASH_TABLE* self, size_t idx, bool forward) {
    return forward ?
        (idx + 1) % self->totalCapacity
        : (idx + self->totalCapacity - 1) % self->totalCapacity;
}


static size_t hashTableAux_homeIndex(const T_HASH_TABLE* self, const __ptr_t element) {
    return self->hashElement(element) % self->totalCapacity;
}


// Searching to both sides from the home index. There is always a free slot (load factor < 1).
static size_t hashTableAux_findFreeIndex(const T_HASH_TABLE* self, const __ptr_t element) {
    size_t left = hashTableAux_homeIndex(self, element);
    size_t right = left;

    while (true) {
        if (hashTableAux_elementAt(self, left) == NULL)
            return left;

        if (hashTableAux_elementAt(self, right) == NULL)
            return right;

        left = hashTableAux_stepIndex(self, left, false);
        right = hashTableAux_stepIndex(self, right, true);
    }
}


// A never used empty slot ends the probe in that direction. Removed slots don't.
static bool hashTableAux_slotMatches(const T_HASH_TABLE* self, size_t idx, const __ptr_t element, bool* endOfProbe) {
    hashTableSlot_t slot = hashTableAux_getSlot(self, idx);
    __ptr_t current = slot.leaf->elements[slot.pos];

    if (current == NULL) {
        *endOfProbe = !slot.leaf->removedFlag[slot.pos];
        return false;
    }

    return self->cmpElement(current, element) == 0;
}


static bool hashTableAux_findElementIndex(const T_HASH_TABLE* self, const __ptr_t element, size_t* idx) {
    size_t left = hashTableAux_homeIndex(self, element);
    size_t right = left;
    bool leftFinished = false, rightFinished = false;

    for (size_t distance = 0; distance <= self->totalCapacity / 2 && (!leftFinished || !rightFinished); distance++) {
        if (!leftFinished && hashTableAux_slotMatches(self, left, element, &leftFinished)) {
            *idx = left;
            return true;
        }

        if (!rightFinished && hashTableAux_slotMatches(self, right, element, &rightFinished)) {
            *idx = right;
            return true;
        }

        left = hashTableAux_stepIndex(self, left, false);
        right = hashTableAux_stepIndex(self, right, true);
    }

    return false;
}


static void hashTableAux_placeElement(T_HASH_TABLE* self, size_t idx, __ptr_t element, bool deepCopied) {
    hashTableSlot_t slot = hashTableAux_getSlot(self, idx);

    if (slot.leaf->removedFlag[slot.pos])
        self->removedCount--;

    slot.leaf->elements[slot.pos] = element;
    slot.leaf->removedFlag[slot.pos] = false;
    slot.leaf->deepCopied[slot.pos] = deepCopied;
    self->size++;
}


// If 'elements' is NULL, the deep copied elements are deleted. Otherwise, all of them are moved there.
static void hashTableAux_takeOutAllElements(T_HASH_TABLE* self, __ptr_t* elements, bool* deepCopied) {
    size_t taken = 0;

    for (size_t idx = 0; idx < self->leafNodeCount * HASH_CAPACITY_PER_LEVEL; idx++) {
        hashTableSlot_t slot = hashTableAux_getSlot(self, idx);
        __ptr_t element = slot.leaf->elements[slot.pos];

        if (element != NULL) {
            if (elements != NULL) {
                elements[taken] = element;
                deepCopied[taken] = slot.leaf->deepCopied[slot.pos];
            } else if (self->deleteElement != NULL && slot.leaf->deepCopied[slot.pos])
                self->deleteElement(element);

            taken++;
        }

        slot.leaf->elements[slot.pos] = NULL;
        slot.leaf->removedFlag[slot.pos] = false;
        slot.leaf->deepCopied[slot.pos] = false;
    }

    self->size = 0;
    self->removedCount = 0;
}


static bool hashTableAux_rehash(T_HASH_TABLE* self, size_t newTotalCapacity) {
    size_t size = self->size;
    __ptr_t* elements = malloc(size * sizeof(__ptr_t));
    bool* deepCopied = malloc(size * sizeof(bool));
    bool success = (size == 0) || (elements != NULL && deepCopied != NULL);

    size_t leavesNeeded = newTotalCapacity / HASH_CAPACITY_PER_LEVEL;
    if (success && leavesNeeded > self->leafNodeCount)
        success = hashTableAux_addLeaves(self, leavesNeeded - self->leafNodeCount);

    if (success) {
        hashTableAux_takeOutAllElements(self, elements, deepCopied);
        self->totalCapacity = newTotalCapacity;

        for (size_t i = 0; i < size; i++) {
            size_t idx = hashTableAux_findFreeIndex(self, elements[i]);
            hashTableAux_placeElement(self, idx, elements[i], deepCopied[i]);
        }
    }

    free(elements);
    free(deepCopied);
    return success;
}


// Removed marks also count as used slots. If most of them are removed marks, cleaning is enough.
static bool hashTableAux_ensureRoomForOneMore(T_HASH_TABLE* self) {
    double capacity = (double) self->totalCapacity;
    double usedSlots = (double) (self->size + self->removedCount + 1);

    if (usedSlots / capacity <= HASH_MAX_LOAD_FACTOR)
        return true;

    bool mustGrow = (double) (self->size + 1) / capacity > HASH_MAX_LOAD_FACTOR / 2;
    return hashTableAux_rehash(self, mustGrow ? self->totalCapacity * 2 : self->totalCapacity);
}


// Forward search (without wrapping). Returns 'totalCapacity' if there are no more elements.
static size_t hashTableAux_findOccupiedFrom(const T_HASH_TABLE* self, size_t idx) {
    while (idx < self->totalCapacity && hashTableAux_elementAt(self, idx) == NULL)
        idx++;

    return idx;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_HASH_TABLE* HashTable_new(size_t initialCapacity, T_FUNC_DELETE deleteElement, T_FUNC_COMPARE cmpElement, T_FUNC_HASH hashElement) {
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
        HashTable_delete(table);
        return NULL;
    }

    return table;
}


void HashTable_delete(T_HASH_TABLE* self) {
    if (self == NULL) return;

    if (self->root != NULL) {
        HashTable_clear(self);

        for (size_t i = 0; i < self->rootCapacity; i++)
            hashTableAux_deleteLevelRecursively(self->root[i], 1);
    }

    free(self->root);
    free(self->iter);
    free(self);
}


void HashTable_clear(T_HASH_TABLE* self) {
    if (self == NULL) return;

    hashTableAux_takeOutAllElements(self, NULL, NULL);
    HashTableIter_stop(self->iter);
}


size_t HashTable_size(const T_HASH_TABLE* self) {
    return (self == NULL) ? 0 : self->size;
}


bool HashTable_add(T_HASH_TABLE* self, __ptr_t element) {
    return HashTable_addCopy(self, element, NULL);
}


bool HashTable_addCopy(T_HASH_TABLE* self, __ptr_t element, T_FUNC_CLONE copyElement) {
    if (self == NULL || element == NULL) return false;

    size_t existingIdx;
    if (hashTableAux_findElementIndex(self, element, &existingIdx)) return true;

    if (!hashTableAux_ensureRoomForOneMore(self)) return false;

    bool deepCopied = (copyElement != NULL);
    if (deepCopied) {
        element = copyElement(element);
        if (element == NULL) return false;
    }

    size_t idx = hashTableAux_findFreeIndex(self, element);
    hashTableAux_placeElement(self, idx, element, deepCopied);
    return true;
}


__ptr_t HashTable_get(const T_HASH_TABLE* self, const __ptr_t element) {
    if (self == NULL || element == NULL) return NULL;

    size_t idx;
    return hashTableAux_findElementIndex(self, element, &idx) ? hashTableAux_elementAt(self, idx) : NULL;
}


__ptr_t HashTable_getRandom(const T_HASH_TABLE* self) {
    if (self == NULL || self->size == 0) return NULL;

    size_t left = (size_t) rand() % self->totalCapacity;
    size_t right = left;

    while (true) {
        __ptr_t element = hashTableAux_elementAt(self, left);
        if (element != NULL) return element;

        element = hashTableAux_elementAt(self, right);
        if (element != NULL) return element;

        left = hashTableAux_stepIndex(self, left, false);
        right = hashTableAux_stepIndex(self, right, true);
    }
}


bool HashTable_contains(const T_HASH_TABLE* self, const __ptr_t element) {
    return HashTable_get(self, element) != NULL;
}


bool HashTable_isDeepCopied(const T_HASH_TABLE* self, const __ptr_t element) {
    if (self == NULL || element == NULL) return false;

    size_t idx;
    if (!hashTableAux_findElementIndex(self, element, &idx)) return false;

    hashTableSlot_t slot = hashTableAux_getSlot(self, idx);
    return slot.leaf->deepCopied[slot.pos];
}


__ptr_t HashTable_remove(T_HASH_TABLE* self, const __ptr_t element, bool deleteOriginalElement) {
    if (self == NULL || element == NULL) return NULL;

    size_t idx;
    if (!hashTableAux_findElementIndex(self, element, &idx)) return NULL;

    hashTableSlot_t slot = hashTableAux_getSlot(self, idx);
    __ptr_t removed = slot.leaf->elements[slot.pos];
    bool deepCopied = slot.leaf->deepCopied[slot.pos];

    slot.leaf->elements[slot.pos] = NULL;
    slot.leaf->removedFlag[slot.pos] = true;
    slot.leaf->deepCopied[slot.pos] = false;
    self->removedCount++;
    self->size--;

    if (deleteOriginalElement && deepCopied && self->deleteElement != NULL) {
        self->deleteElement(removed);
        return NULL;
    }

    return removed;
}


HashTableIter* HashTableIter_begin(const T_HASH_TABLE* associated) {
    if (associated == NULL) return NULL;

    HashTableIter* iter = associated->iter;
    iter->table = associated;
    iter->visited = 0;
    iter->active = (associated->size > 0);
    iter->globalIdx = iter->active ? hashTableAux_findOccupiedFrom(associated, 0) : 0;
    return iter;
}


void HashTableIter_stop(HashTableIter* self) {
    if (self == NULL) return;

    self->active = false;
    self->globalIdx = 0;
    self->visited = 0;
}


bool HashTableIter_next(HashTableIter* self) {
    if (!HashTableIter_hasNext(self)) return false;

    self->visited++;
    if (self->visited >= self->table->size)
        HashTableIter_stop(self);
    else
        self->globalIdx = hashTableAux_findOccupiedFrom(self->table, self->globalIdx + 1);

    return true;
}


bool HashTableIter_hasNext(const HashTableIter* self) {
    return (self != NULL && self->active);
}


__ptr_t HashTableIter_get(const HashTableIter* self) {
    return (!HashTableIter_hasNext(self)) ? NULL : hashTableAux_elementAt(self->table, self->globalIdx);
}
