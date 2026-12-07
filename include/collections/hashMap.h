#ifndef HASH_MAP_COLLECTION_H
#define HASH_MAP_COLLECTION_H

#include <collections/types.h>
#include <moreTypes_advanced.h>

typedef struct __hashMapIter__ HashMapIter;


/*===================================================================================================*/
/*-------------------------------------------- FUNCTIONS --------------------------------------------*/
/*===================================================================================================*/

T_HASH_MAP* HashMap_new(type_t keyType, size_t initialCapacity);

// HashMap_clone(), HashMap_delete(), and HashMap_compare() declared in <collections/types.h>

// Keys are deep copied by default. Values are not.
bool HashMap_enableKeyDeepCopyMode(T_HASH_MAP* self, bool enabled);

bool HashMap_enableValueDeepCopyMode(T_HASH_MAP* self, bool enabled);

void HashMap_clear(T_HASH_MAP* self);

size_t HashMap_size(const T_HASH_MAP* self);

type_t HashMap_keyType(const T_HASH_MAP* self);

type_t HashMap_valueType(const T_HASH_MAP* self, const __ptr_t key);

// If the key exists, its value is replaced. The old one is returned in '*oldValue' (caller owns it) or deleted if NULL.
bool HashMap_add(T_HASH_MAP* self, __ptr_t key, __ptr_t value, type_t valueType, __ptr_t* oldValue);

__ptr_t HashMap_get(const T_HASH_MAP* self, const __ptr_t key);
#define HashMap_get_(self, key, type_cast) *(type_cast*) HashMap_get(self, key)

// The value is returned in '*removed' (caller owns it) or deleted if NULL.
bool HashMap_remove(T_HASH_MAP* self, const __ptr_t key, __ptr_t* removed);

bool HashMap_contains(const T_HASH_MAP* self, const __ptr_t key);


/*====================================================================================================*/
/*---------------------------------------- ITERATOR FUNCTIONS ----------------------------------------*/
/*====================================================================================================*/

HashMapIter* HashMapIter_begin(const T_HASH_MAP* associated);

void HashMapIter_stop(HashMapIter* self);

bool HashMapIter_next(HashMapIter* self);

bool HashMapIter_hasNext(const HashMapIter* self);

const __ptr_t HashMapIter_getKey(const HashMapIter* self);
#define HashMapIter_getKey_(self, type_cast) *(type_cast*) HashMapIter_getKey(self)

__ptr_t HashMapIter_getValue(const HashMapIter* self);
#define HashMapIter_getValue_(self, type_cast) *(type_cast*) HashMapIter_getValue(self)

type_t HashMapIter_getValueType(const HashMapIter* self);


#endif // HASH_MAP_COLLECTION_H