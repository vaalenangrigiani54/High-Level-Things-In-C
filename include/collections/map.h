#ifndef MAP_COLLECTION_H
#define MAP_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>

typedef struct __mapIter__* mapIter_t;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_MAP* Map_new(type_t keyType, size_t initialCapacity);

// Map_clone(), Map_delete(), and Map_compare() declared in <collections/types.h>

// Keys are deep copied by default. Values are not.
bool Map_enableKeyDeepCopyMode(T_MAP* self, bool enabled);

bool Map_enableValueDeepCopyMode(T_MAP* self, bool enabled);

void Map_clear(T_MAP* self);

size_t Map_size(const T_MAP* self);

type_t Map_keyType(const T_MAP* self);

type_t Map_valueType(const T_MAP* self, const __ptr_t key);

// If the key exists, its value is replaced. The old one is returned in '*oldValue' (caller owns it) or deleted if NULL.
bool Map_add(T_MAP* self, __ptr_t key, __ptr_t value, type_t valueType, __ptr_t* oldValue);

__ptr_t Map_get(const T_MAP* self, const __ptr_t key);
#define Map_get_(self, key, type_cast) *(type_cast*) Map_get(self, key)

// The value is returned in '*removed' (caller owns it) or deleted if NULL.
bool Map_remove(T_MAP* self, const __ptr_t key, __ptr_t* removed);

bool Map_contains(const T_MAP* self, const __ptr_t key);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

mapIter_t MapIter_begin(const T_MAP* associated);

void MapIter_stop(mapIter_t self);

bool MapIter_next(mapIter_t self);

bool MapIter_hasNext(const mapIter_t self);

const __ptr_t MapIter_getKey(const mapIter_t self);
#define MapIter_getKey_(self, type_cast) *(type_cast*) MapIter_getKey(self)

__ptr_t MapIter_getValue(const mapIter_t self);
#define MapIter_getValue_(self, type_cast) *(type_cast*) MapIter_getValue(self)

type_t MapIter_getValueType(const mapIter_t self);


#endif // MAP_COLLECTION_H