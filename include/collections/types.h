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

#ifndef T_MAP
    // Data type for hash maps.
    typedef struct __map__ Map;
    #define T_MAP Map
#endif

#ifndef T_SET
    // Data type for hash sets.
    typedef struct __set__ Set;
    #define T_SET Set
#endif


/*=================================================*/
/*-------------------- CLONERS --------------------*/
/*=================================================*/

T_STRING* clone_str(const T_STRING* str);

T_LIST* clone_list(const T_LIST* list);

T_ARRAY* clone_array(const T_ARRAY* array);

T_BIT_ARRAY* clone_bitArray(const T_BIT_ARRAY* bArray);

T_TUPLE* clone_tuple(const T_TUPLE* tuple);

T_MAP* clone_map(const T_MAP* map);

T_SET* clone_set(const T_SET* set);


/*==================================================*/
/*------------------- DESTROYERS -------------------*/
/*==================================================*/

void delete_str(T_STRING* str);

void delete_list(T_LIST* list);

void delete_array(T_ARRAY* array);

void delete_bitArray(T_BIT_ARRAY* bArray);

void delete_tuple(T_TUPLE* tuple);

void delete_hashTable(T_HASH_TABLE* table);

void delete_map(T_MAP* map);

void delete_set(T_SET* set);


/*=================================================*/
/*------------------ COMPARATORS ------------------*/
/*=================================================*/

int32_t compare_str(const T_STRING* str1, const T_STRING* str2);

int32_t compare_list(const T_LIST* list1, const T_LIST* list2);

int32_t compare_array(const T_ARRAY* array1, const T_ARRAY* array2);

int32_t compare_bitArray(const T_BIT_ARRAY* bArray1, const T_BIT_ARRAY* bArray2);

int32_t compare_tuple(const T_TUPLE* tuple1, const T_TUPLE* tuple2);

int32_t compare_map(const T_MAP* map1, const T_MAP* map2);

int32_t compare_set(const T_SET* set1, const T_SET* set2);


/*=================================================*/
/*-------------------- HASHERS --------------------*/
/*=================================================*/

uint64_t hash_str(const T_STRING* str);

uint64_t hash_tuple(const T_TUPLE* tuple);


#endif // COLLECTIONS_TYPES_H