#ifndef COLLECTIONS_TYPES_H
/**
 * You shouldn't include this header manually in your projects. It is not useful.
 */
#define COLLECTIONS_TYPES_H

#include <stdint.h>


#ifndef T_STRING
    // Data type for strings.
    typedef struct __str__ String;
    #define T_STRING String
#endif

#ifndef T_LIST
    // Data type for linked lists.
    typedef struct __list__ List;
    #define T_LIST List
#endif

#ifndef T_ARRAY
    // Data type for array lists.
    typedef struct __array__ Array;
    #define T_ARRAY Array
#endif

#ifndef T_BIT_ARRAY
    // Data type for arrays of bits.
    typedef struct __bitarray__ BitArray;
    #define T_BIT_ARRAY BitArray
#endif

#ifndef T_TUPLE
    // Data type for tuples.
    typedef struct __tuple__ Tuple;
    #define T_TUPLE Tuple
#endif

#ifndef T_HASH_TABLE
    // Data type for hash tables.
    typedef struct __hashTable__ HashTable;
    #define T_HASH_TABLE HashTable
#endif

#ifndef T_HASH_MAP
    // Data type for hash maps.
    typedef struct __hashMap__ HashMap;
    #define T_HASH_MAP HashMap
#endif

#ifndef T_HASH_SET
    // Data type for hash sets.
    typedef struct __hashSet__ HashSet;
    #define T_HASH_SET HashSet
#endif


/*=================================================*/
/*-------------------- CLONERS --------------------*/
/*=================================================*/

T_STRING* String_clone(const T_STRING* self);

T_LIST* List_clone(const T_LIST* self);

T_ARRAY* Array_clone(const T_ARRAY* self);

T_BIT_ARRAY* BitArray_clone(const T_BIT_ARRAY* self);

T_TUPLE* Tuple_clone(const T_TUPLE* self);

T_HASH_MAP* HashMap_clone(const T_HASH_MAP* self);

T_HASH_SET* HashSet_clone(const T_HASH_SET* self);


/*==================================================*/
/*------------------- DESTROYERS -------------------*/
/*==================================================*/

void String_delete(T_STRING* self);

void List_delete(T_LIST* self);

void Array_delete(T_ARRAY* self);

void BitArray_delete(T_BIT_ARRAY* self);

void Tuple_delete(T_TUPLE* self);

void HashTable_delete(T_HASH_TABLE* self);

void HashMap_delete(T_HASH_MAP* self);

void HashSet_delete(T_HASH_SET* self);


/*=================================================*/
/*------------------ COMPARATORS ------------------*/
/*=================================================*/

int32_t String_compare(const T_STRING* self, const T_STRING* other);

int32_t List_compare(const T_LIST* self, const T_LIST* other);

int32_t Array_compare(const T_ARRAY* self, const T_ARRAY* other);

int32_t BitArray_compare(const T_BIT_ARRAY* self, const T_BIT_ARRAY* other);

int32_t Tuple_compare(const T_TUPLE* self, const T_TUPLE* other);

int32_t HashMap_compare(const T_HASH_MAP* self, const T_HASH_MAP* other);

int32_t HashSet_compare(const T_HASH_SET* self, const T_HASH_SET* other);


/*=================================================*/
/*-------------------- HASHERS --------------------*/
/*=================================================*/

uint64_t String_hash(const T_STRING* self);

uint64_t Tuple_hash(const T_TUPLE* self);


#endif // COLLECTIONS_TYPES_H