#ifndef DICT_DATA_STRUCTURE_H
#define DICT_DATA_STRUCTURE_H

#include <dataStructures/types.h>
#include <moreTypes_advanced.h>

typedef struct __dictIter__* dictIter_t;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_DICTIONARY* new_dict(type_t keyType, size_t initialCapacity);

// clone_dict(), delete_dict(), and compare_dict() declared in <dataStructures/types.h>

// Keys are deep copied by default. Values are not.
bool dict_enableKeyDeepCopyMode(T_DICTIONARY* dict, bool enabled);

bool dict_enableValueDeepCopyMode(T_DICTIONARY* dict, bool enabled);

void dict_clear(T_DICTIONARY* dict);

size_t dict_size(const T_DICTIONARY* dict);

type_t dict_keyType(const T_DICTIONARY* dict);

type_t dict_valueType(const T_DICTIONARY* dict, const __ptr_t key);

// If the key exists, its value is replaced. The old one is returned in '*oldValue' (caller owns it) or deleted if NULL.
bool dict_add(T_DICTIONARY* dict, __ptr_t key, __ptr_t value, type_t valueType, __ptr_t* oldValue);

__ptr_t dict_get(const T_DICTIONARY* dict, const __ptr_t key);
#define dict_get_(dict, key, type_cast) *(type_cast*) dict_get(dict, key)

// The value is returned in '*removed' (caller owns it) or deleted if NULL.
bool dict_remove(T_DICTIONARY* dict, const __ptr_t key, __ptr_t* removed);

bool dict_contains(const T_DICTIONARY* dict, const __ptr_t key);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

dictIter_t dictIter_begin(const T_DICTIONARY* associated);

void dictIter_stop(dictIter_t iter);

bool dictIter_next(dictIter_t iter);

bool dictIter_hasNext(const dictIter_t iter);

const __ptr_t dictIter_getKey(const dictIter_t iter);
#define dictIter_getKey_(iter, type_cast) *(type_cast*) dictIter_getKey(iter)

__ptr_t dictIter_getValue(const dictIter_t iter);
#define dictIter_getValue_(iter, type_cast) *(type_cast*) dictIter_getValue(iter)

type_t dictIter_getValueType(const dictIter_t iter);


#endif // DICT_DATA_STRUCTURE_H