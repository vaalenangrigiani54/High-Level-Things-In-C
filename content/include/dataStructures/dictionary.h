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

bool dict_enableDeepCopyMode(T_DICTIONARY* dict, bool enabled);

size_t dict_size(const T_DICTIONARY* dict);

type_t dict_keyType(const T_DICTIONARY* dict);

type_t dict_valueType(const T_DICTIONARY* dict);

bool dict_add(T_DICTIONARY* dict, const __ptr_t key, __ptr_t value, __ptr_t* old);

__ptr_t dict_get(const T_DICTIONARY* dict, const __ptr_t key);
#define dict_get_(dict, type_cast) *(type_cast*) dict_get(dict)

__ptr_t dict_getRandomKey(const T_DICTIONARY* dict);
#define dict_getRandomKey_(dict, type_cast) *(type_cast*) dict_getRandomKey(dict)

__ptr_t dict_remove(T_DICTIONARY* dict, __ptr_t element);
#define dict_remove_(dict, element, type_cast) *(type_cast*) dict_remove(dict, element)

bool dict_contains(const T_DICTIONARY* dict, const __ptr_t key);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

dictIterator_t dictIter_begin(T_DICTIONARY* associated);

bool dictIter_next(dictIterator_t iter);

bool dictIter_hasNext(const dictIterator_t iter);

__ptr_t dictIter_getKey(const dictIterator_t iter);
#define dictIter_getKey_(iter, type_cast) *(type_cast*) dictIter_getKey(iter)


#endif // DICT_DATA_STRUCTURE_H