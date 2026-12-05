#ifndef MAP_COLLECTION_H
#define MAP_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>

typedef struct __mapIter__* mapIter_t;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_MAP* new_map(type_t keyType, size_t initialCapacity);

// clone_map(), delete_map(), and compare_map() declared in <collections/types.h>

// Keys are deep copied by default. Values are not.
bool map_enableKeyDeepCopyMode(T_MAP* map, bool enabled);

bool map_enableValueDeepCopyMode(T_MAP* map, bool enabled);

void map_clear(T_MAP* map);

size_t map_size(const T_MAP* map);

type_t map_keyType(const T_MAP* map);

type_t map_valueType(const T_MAP* map, const __ptr_t key);

// If the key exists, its value is replaced. The old one is returned in '*oldValue' (caller owns it) or deleted if NULL.
bool map_add(T_MAP* map, __ptr_t key, __ptr_t value, type_t valueType, __ptr_t* oldValue);

__ptr_t map_get(const T_MAP* map, const __ptr_t key);
#define map_get_(map, key, type_cast) *(type_cast*) map_get(map, key)

// The value is returned in '*removed' (caller owns it) or deleted if NULL.
bool map_remove(T_MAP* map, const __ptr_t key, __ptr_t* removed);

bool map_contains(const T_MAP* map, const __ptr_t key);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

mapIter_t mapIter_begin(const T_MAP* associated);

void mapIter_stop(mapIter_t iter);

bool mapIter_next(mapIter_t iter);

bool mapIter_hasNext(const mapIter_t iter);

const __ptr_t mapIter_getKey(const mapIter_t iter);
#define mapIter_getKey_(iter, type_cast) *(type_cast*) mapIter_getKey(iter)

__ptr_t mapIter_getValue(const mapIter_t iter);
#define mapIter_getValue_(iter, type_cast) *(type_cast*) mapIter_getValue(iter)

type_t mapIter_getValueType(const mapIter_t iter);


#endif // MAP_COLLECTION_H