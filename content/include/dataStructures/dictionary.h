#ifndef DICT_DATA_STRUCTURE_H
#define DICT_DATA_STRUCTURE_H

#include <dataStructures/types.h>
#include <moreTypes_advanced.h>

#ifndef dictIterator_t
    #define dictIterator_t struct __dictIter__*
#endif


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_DICTIONARY* new_dict(type_t keyType, type_t valueType, size_t initialCapacity);

// clone_dict(), delete_dict(), and compare_dict() declared in <dataStructures/types.h>

bool dict_enableKeyDeepCopyMode(T_DICTIONARY* dict, bool enabled);

bool dict_enableValueDeepCopyMode(T_DICTIONARY* dict, bool enabled);

void dict_clear(T_DICTIONARY* dict);

size_t dict_size(const T_DICTIONARY* dict);

type_t dict_keyType(const T_DICTIONARY* dict);

type_t dict_valueType(const T_DICTIONARY* dict);

bool dict_add(T_DICTIONARY* dict, __ptr_t key, __ptr_t value, __ptr_t* oldValue);

__ptr_t dict_get(const T_DICTIONARY* dict, const __ptr_t key);
#define dict_get_(dict, type_cast) *(type_cast*) dict_get(dict)

bool dict_remove(T_DICTIONARY* dict, __ptr_t key, __ptr_t* removed);

bool dict_contains(const T_DICTIONARY* dict, const __ptr_t key);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

dictIterator_t dictIter_begin(T_DICTIONARY* associated);

bool dictIter_next(dictIterator_t iter);

bool dictIter_hasNext(const dictIterator_t iter);

const __ptr_t dictIter_getKey(const dictIterator_t iter);
#define dictIter_getKey_(iter, type_cast) *(type_cast*) dictIter_getKey(iter)

__ptr_t dictIter_getValue(const dictIterator_t iter);
#define dictIter_getValue_(iter, type_cast) *(type_cast*) dictIter_getValue(iter)


#endif // DICT_DATA_STRUCTURE_H