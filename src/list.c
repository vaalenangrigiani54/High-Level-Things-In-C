#include <collections/list.h>
#include <collections/array.h>
#include <collections/tuple.h>
#include <comparators.h>


typedef struct __listNode__ {
    __ptr_t element;
    struct __listNode__* prev;
    struct __listNode__* next;
    bool deepCopied;
} listNode_t;

struct __listIter__ {
    listNode_t* node;
    size_t pos;
};

struct __list__ {
    listNode_t* first;
    listNode_t* last;
    size_t size;
    struct __listIter__ iter;
    type_t type;
    bool deepCopyMode;
};


/*===================================================================================================*/
/*--------------------------------------- AUXILIARY FUNCTIONS ---------------------------------------*/
/*===================================================================================================*/


static listNode_t* listAux_createNode(T_LIST* self, __ptr_t element) {
    listNode_t* node = calloc(1, sizeof(listNode_t));
    if (node == NULL) return NULL;

    T_FUNC_CLONE clone = type_getCloneFunction(self->type);
    if (self->deepCopyMode && element != NULL && clone != NULL) {
        node->element = clone(element);
        if (node->element == NULL) {
            free(node);
            return NULL;
        }

        node->deepCopied = true;
    } else
        node->element = element;

    return node;
}


static void listAux_addNodeBetween(T_LIST* self, listNode_t* nodeToAdd, listNode_t* nodeLeft, listNode_t* nodeRight) {
    nodeToAdd->prev = nodeLeft;
    nodeToAdd->next = nodeRight;
    
    if (nodeLeft == NULL)
        self->first = nodeToAdd;
    else
        nodeLeft->next = nodeToAdd;

    if (nodeRight == NULL)
        self->last = nodeToAdd;
    else
        nodeRight->prev = nodeToAdd;
}


static listNode_t* listAux_getNodeAtPos(const T_LIST* self, size_t pos) {
    bool fromLeft = pos < self->size >> 1;
    listNode_t* node;
    size_t i;

    if (fromLeft) {
        node = self->first;
        i = 0;
    } else {
        node = self->last;
        i = self->size - 1;
    }

    while (i != pos) {
        if (fromLeft) {
            node = node->next;
            i++;
        } else {
            node = node->prev;
            i--;
        }
    }

    return node;
}


static void listAux_removeNode(T_LIST* self, listNode_t* node) {
    if (node == NULL) return;

    listNode_t* prevNode = node->prev;
    listNode_t* nextNode = node->next;

    if (prevNode == NULL)
        self->first = nextNode;
    else
        prevNode->next = nextNode;

    if (nextNode == NULL)
        self->last = prevNode;
    else
        nextNode->prev = prevNode;
}


static T_LIST* listAux_extendRightOrLeft(T_LIST* self, const T_LIST* newElements, bool (*add)(T_LIST*, __ptr_t), bool listWasCloned) {
    bool deepCopyModeAux = self->deepCopyMode;
    self->deepCopyMode = newElements->deepCopyMode;
    listNode_t* node = newElements->first;

    while (node != NULL) {
        if (!add(self, node->element)) {
            if (listWasCloned)
                List_delete(self);
            
            self->deepCopyMode = deepCopyModeAux;
            return NULL;
        }

        node = node->next;
    }
    
    self->deepCopyMode = deepCopyModeAux;
    return self;
}


static void listAux_swapElements(listNode_t* node1, listNode_t* node2) {
    __ptr_t elemAux = node1->element;
    bool deepCopiedAux = node1->deepCopied;
    node1->element = node2->element;
    node1->deepCopied = node2->deepCopied;
    node2->element = elemAux;
    node2->deepCopied = deepCopiedAux;
}


// Merges two sorted chains (linked only by 'next'). Without 'cmp', it merges randomly: the
// probability of taking a node is proportional to its chain size, so every result is equally likely.
static listNode_t* listAux_mergeChains(listNode_t* left, size_t leftSize, listNode_t* right, size_t rightSize, T_FUNC_COMPARE cmp) {
    listNode_t head = { 0 };
    listNode_t* tail = &head;

    while (leftSize > 0 && rightSize > 0) {
        bool leftGoesFirst = (cmp == NULL) ?
            ((size_t) rand() % (leftSize + rightSize) < leftSize)
            : (cmp(left->element, right->element) <= 0);

        if (leftGoesFirst) {
            tail->next = left;
            left = left->next;
            leftSize--;
        } else {
            tail->next = right;
            right = right->next;
            rightSize--;
        }

        tail = tail->next;
    }

    tail->next = (leftSize > 0) ? left : right;
    return head.next;
}


// Sorts a chain of 'size' nodes ending with NULL. Only 'next' links are updated.
static listNode_t* listAux_mergeSortChain(listNode_t* first, size_t size, T_FUNC_COMPARE cmp) {
    if (size <= 1) return first;

    size_t leftSize = size >> 1;
    listNode_t* leftLast = first;
    for (size_t i = 1; i < leftSize; i++)
        leftLast = leftLast->next;

    listNode_t* right = leftLast->next;
    leftLast->next = NULL;

    listNode_t* left = listAux_mergeSortChain(first, leftSize, cmp);
    right = listAux_mergeSortChain(right, size - leftSize, cmp);
    return listAux_mergeChains(left, leftSize, right, size - leftSize, cmp);
}


static void listAux_mergeSort(T_LIST* self, T_FUNC_COMPARE cmp) {
    self->first = listAux_mergeSortChain(self->first, self->size, cmp);

    // Rebuilding 'prev' links and 'last'
    listNode_t* prev = NULL;
    for (listNode_t* node = self->first; node != NULL; node = node->next) {
        node->prev = prev;
        prev = node;
    }

    self->last = prev;
}



/*====================================================================================================*/
/*----------------------------------------- HEADER FUNCTIONS -----------------------------------------*/
/*====================================================================================================*/


T_LIST* List_new(type_t type) {
    T_LIST* list = calloc(1, sizeof(T_LIST));
    if (list == NULL) return NULL;

    list->type = type;
    return list;
}


T_LIST* List_newFromArray(const T_ARRAY* array) {
    if (array == NULL) return NULL;

    T_LIST* list = List_new(Array_type(array));
    if (list == NULL) return NULL;

    list->deepCopyMode = Array_deepCopyMode(array);
    size_t arraySize = Array_size(array);

    for (size_t i = 0; i < arraySize; i++) {
        if (!List_addLast(list, Array_get(array, i))) {
            List_delete(list);
            return NULL;
        }
    }

    return list;
}


T_LIST* List_newFromTuple(const T_TUPLE* tuple) {
    if (tuple == NULL) return NULL;

    T_LIST* list = List_new(Tuple_type(tuple));
    if (list == NULL) return NULL;

    list->deepCopyMode = Tuple_deepCopyMode(tuple);
    size_t tupleSize = Tuple_size(tuple);

    for (size_t i = 0; i < tupleSize; i++) {
        if (!List_addLast(list, Tuple_get(tuple, i))) {
            List_delete(list);
            return NULL;
        }
    }

    return list;
}


T_LIST* List_clone(const T_LIST* self) {
    if (self == NULL) return NULL;

    T_LIST* cloned = List_new(self->type);
    if (cloned == NULL) return NULL;

    cloned->deepCopyMode = self->deepCopyMode;

    if (!List_extendRight(cloned, self, false)) {
        List_delete(cloned);
        return NULL;
    }

    return cloned;
}


void List_delete(T_LIST* self) {
    List_clear(self);
    free(self);
}


int32_t List_compare(const T_LIST* self, const T_LIST* other) {
    if (self == NULL || other == NULL)
        return compare_pointer(self, other);
    
    if (self->size != other->size)
        return (self->size > other->size) ? 1 : -1;

    int32_t diff = (int32_t) self->type - (int32_t) other->type;
    if (diff != 0) return diff;

    T_FUNC_COMPARE cmp = type_getCompareFunction(self->type);
    if (cmp == NULL) cmp = compare_pointer;

    listNode_t* node1 = self->first;
    listNode_t* node2 = other->first;

    while (node1 != NULL && node2 != NULL) {
        __ptr_t elem1 = node1->element;
        __ptr_t elem2 = node2->element;

        if (elem1 == NULL || elem2 == NULL)
            diff = compare_pointer(elem1, elem2);
        else
            diff = cmp(elem1, elem2);

        if (diff != 0) return diff;

        node1 = node1->next;
        node2 = node2->next;
    }

    return 0;
}


bool List_enableDeepCopyMode(T_LIST* self, bool enabled) {
    if (self == NULL) return false;

    self->deepCopyMode = enabled;
    return true;
}


bool List_deepCopyMode(const T_LIST* self) {
    return (self == NULL) ? false : self->deepCopyMode;
}


bool List_markElementAsDeepCopied(T_LIST* self, size_t pos, bool deepCopied) {
    if (self == NULL || pos >= self->size) return false;

    listNode_t* node = listAux_getNodeAtPos(self, pos);
    if (node == NULL) return false;

    node->deepCopied = deepCopied;
    return true;
}


void List_clear(T_LIST* self) {
    if (self == NULL) return;

    T_FUNC_DELETE delete = type_getDeleteFunction(self->type);
    listNode_t* node = self->first;

    while (node != NULL) {
        self->first = self->first->next;

        if (node->element != NULL && delete != NULL && node->deepCopied)
            delete(node->element);

        free(node);
        node = self->first;
    }

    self->last = NULL;
    self->size = 0;
}


size_t List_size(const T_LIST* self) {
    return (self == NULL) ? 0 : self->size;
}


type_t List_type(const T_LIST* self) {
    return (self == NULL) ? TYPE_ARBITRARY : self->type;
}


bool List_add(T_LIST* self, __ptr_t element, size_t pos) {
    if (self == NULL || pos > self->size) return false;

    listNode_t* node = listAux_createNode(self, element);
    if (node == NULL) return false;

    // Adding at the end: there is no node at 'pos'
    listNode_t* nextNode = (pos == self->size) ? NULL : listAux_getNodeAtPos(self, pos);
    listNode_t* prevNode = (nextNode == NULL) ? self->last : nextNode->prev;
    
    listAux_addNodeBetween(self, node, prevNode, nextNode);
    self->size++;
    return true;
}


bool List_addFirst(T_LIST* self, __ptr_t element) {
    return List_add(self, element, 0);
}


bool List_addLast(T_LIST* self, __ptr_t element) {
    if (self == NULL) return false;

    return List_add(self, element, self->size);
}


__ptr_t List_get(const T_LIST* self, size_t pos) {
    if (self == NULL || pos >= self->size) return NULL;

    listNode_t* node = listAux_getNodeAtPos(self, pos);
    return (node == NULL) ? NULL : node->element;
}


__ptr_t List_getFirst(const T_LIST* self) {
    return List_get(self, 0);
}


__ptr_t List_getLast(const T_LIST* self) {
    if (self == NULL || self->size == 0) return NULL;

    return List_get(self, self->size - 1);
}


__ptr_t List_getRandom(const T_LIST* self) {
    return List_get(self, (size_t) rand() % self->size);
}


__ptr_t List_remove(T_LIST* self, size_t pos) {
    if (self == NULL || pos >= self->size) return NULL;

    listNode_t* node = listAux_getNodeAtPos(self, pos);
    if (node == NULL) return NULL;

    listAux_removeNode(self, node);
    __ptr_t removed = node->element;

    free(node);
    self->size--;
    return removed;
}


__ptr_t List_removeFirst(T_LIST* self) {
    return List_remove(self, 0);
}


__ptr_t List_removeLast(T_LIST* self) {
    return List_remove(self, self->size - 1);
}


__ptr_t List_find(const T_LIST* self, T_FUNC_COMPARE cmp, const __ptr_t criteria, size_t* pos) {
    if (self == NULL) return NULL;
    if (cmp == NULL) cmp = compare_pointer;

    size_t _pos = 0;
    listNode_t* node = self->first;
    __ptr_t found = NULL;

    while (node != NULL && cmp(node->element, criteria) != 0) {
        _pos++;
        node = node->next;
    }

    if (node != NULL) found = node->element;
    if (pos != NULL) *pos = _pos;

    return found;
}


int64_t List_sum(const T_LIST* self, int64_t (*func)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (self == NULL || func == NULL) return 0;

    int64_t sum = 0;
    listNode_t* node = self->first;

    while (node != NULL) {
        sum += func(node->element, arg);
        node = node->next;
    }

    return sum;
}


T_LIST* List_filter(const T_LIST* self, bool (*filter)(__ptr_t, __ptr_t), __ptr_t arg) {
    if (self == NULL || filter == NULL) return NULL;
    
    T_LIST* filtered = List_new(self->type);
    if (filtered == NULL) return NULL;

    filtered->deepCopyMode = self->deepCopyMode;
    listNode_t* node = self->first;

    while (node != NULL) {
        if (filter(node->element, arg)) {
            if (!List_addLast(filtered, node->element)) {
                List_delete(filtered);
                return NULL;
            }
        }

        node = node->next;
    }

    return filtered;
}


T_LIST* List_extendLeft(T_LIST* self, const T_LIST* newElements, bool cloneList) {
    self = (cloneList) ? List_clone(self) : self;
    return (self == NULL) ? NULL : listAux_extendRightOrLeft(self, newElements, List_addFirst, cloneList);
}


T_LIST* List_extendRight(T_LIST* self, const T_LIST* newElements, bool cloneList) {
    self = (cloneList) ? List_clone(self) : self;
    return (self == NULL) ? NULL : listAux_extendRightOrLeft(self, newElements, List_addLast, cloneList);
}


T_LIST* List_reverse(T_LIST* self, bool cloneList) {
    self = (cloneList) ? List_clone(self) : self;
    if (self == NULL) return NULL;

    size_t i = 0, limit = self->size >> 1;
    listNode_t* left = self->first;
    listNode_t* right = self->last;

    while (i < limit) {
        listAux_swapElements(left, right);

        i++;
        left = left->next;
        right = right->prev;
    }

    return self;
}


T_LIST* List_sort(T_LIST* self, bool cloneList) {
    if (self == NULL) return NULL;

    return List_sortByKey(self, type_getCompareFunction(self->type), cloneList);
}


T_LIST* List_sortByKey(T_LIST* self, T_FUNC_COMPARE cmp, bool cloneList) {
    self = (cloneList) ? List_clone(self) : self;
    if (self == NULL) return NULL;

    if (cmp == NULL) cmp = compare_pointer;
    
    if (self->size >= 2)
        listAux_mergeSort(self, cmp);
    
    return self;
}


T_LIST* List_shuffle(T_LIST* self, bool cloneList) {
    self = (cloneList) ? List_clone(self) : self;
    if (self == NULL) return NULL;

    if (self->size >= 2)
        listAux_mergeSort(self, NULL);

    return self;
}


// The iterator is internal state, not content: that's why a const list can be iterated
listIterator_t ListIter_begin(const T_LIST* associated) {
    if (associated == NULL) return NULL;

    T_LIST* list = (T_LIST*) associated;
    list->iter.node = list->first;
    list->iter.pos = 0;

    return &list->iter;
}


listIterator_t ListIter_end(const T_LIST* associated) {
    if (associated == NULL) return NULL;

    T_LIST* list = (T_LIST*) associated;
    list->iter.node = list->last;
    list->iter.pos = list->size - 1;

    return &list->iter;
}


bool ListIter_next(listIterator_t self) {
    if (!ListIter_hasNext(self)) return false;

    self->node = self->node->next;
    self->pos += 1;

    return true;
}


bool ListIter_back(listIterator_t self) {
    if (!ListIter_hasNext(self)) return false;

    self->node = self->node->prev;
    self->pos -= 1;
    
    return true;
}


bool ListIter_hasNext(const listIterator_t self) {
    return (self != NULL && self->node != NULL);
}


__ptr_t ListIter_get(const listIterator_t self) {
    return (self == NULL || self->node == NULL) ? NULL : self->node->element;
}


size_t ListIter_getPos(const listIterator_t self) {
    return (self == NULL) ? 0 : self->pos;
}