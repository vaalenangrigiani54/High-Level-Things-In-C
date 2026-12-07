#include <moreTypes_advanced.h>
#include <cloners.h>
#include <comparators.h>
#include <hash.h>
#include <collections/types.h>
#include <unistd.h>

typedef struct __registered_type__ {
    funcClone_t _clone_;
    funcDelete_t _delete_;
    funcCompare_t _compare_;
    funcHash_t _hash_;
} registeredType_t;

static registeredType_t* registeredTypes = NULL;
static int registeredTypes_size = 0;
static int registeredTypes_capacity = 0;


funcClone_t type_getCloneFunction(type_t type) {
    switch (type) {
        case TYPE_INT8: return (funcClone_t) clone_int8;
        case TYPE_INT16: return (funcClone_t) clone_int16;
        case TYPE_INT32: return (funcClone_t) clone_int32;
        case TYPE_INT64: return (funcClone_t) clone_int64;
        case TYPE_FLOAT: return (funcClone_t) clone_float;
        case TYPE_DOUBLE64: return (funcClone_t) clone_double64;
        case TYPE_DOUBLE80: return (funcClone_t) clone_double80;
        case TYPE_CHARACTER: return (funcClone_t) clone_character;
        case TYPE_CHAR_SEQUENCE: return (funcClone_t) clone_charSequence;
        case TYPE_STRING: return (funcClone_t) String_clone;
        case TYPE_LIST: return (funcClone_t) List_clone;
        case TYPE_ARRAY: return (funcClone_t) Array_clone;
        case TYPE_BIT_ARRAY: return (funcClone_t) BitArray_clone;
        case TYPE_TUPLE: return (funcClone_t) Tuple_clone;
        case TYPE_HASH_MAP: return (funcClone_t) HashMap_clone;
        case TYPE_HASH_SET: return (funcClone_t) HashSet_clone;
        default: {
            int32_t idx = (int32_t) type - TYPE_ARBITRARY - 1;
            return (idx >= 0 && idx < registeredTypes_size) ? registeredTypes[idx]._clone_ : NULL;
        };
    }
}


funcDelete_t type_getDeleteFunction(type_t type) {
    switch (type) {
        case TYPE_INT8: return (funcDelete_t) free;
        case TYPE_INT16: return (funcDelete_t) free;
        case TYPE_INT32: return (funcDelete_t) free;
        case TYPE_INT64: return (funcDelete_t) free;
        case TYPE_FLOAT: return (funcDelete_t) free;
        case TYPE_DOUBLE64: return (funcDelete_t) free;
        case TYPE_DOUBLE80: return (funcDelete_t) free;
        case TYPE_CHARACTER: return (funcDelete_t) free;
        case TYPE_CHAR_SEQUENCE: return (funcDelete_t) free;
        case TYPE_STRING: return (funcDelete_t) String_delete;
        case TYPE_LIST: return (funcDelete_t) List_delete;
        case TYPE_ARRAY: return (funcDelete_t) Array_delete;
        case TYPE_BIT_ARRAY: return (funcDelete_t) BitArray_delete;
        case TYPE_TUPLE: return (funcDelete_t) Tuple_delete;
        case TYPE_HASH_MAP: return (funcDelete_t) HashMap_delete;
        case TYPE_HASH_SET: return (funcDelete_t) HashSet_delete;
        default: {
            int32_t idx = (int32_t) type - TYPE_ARBITRARY - 1;
            return (idx >= 0 && idx < registeredTypes_size) ? registeredTypes[idx]._delete_ : NULL;
        };
    }
}


funcCompare_t type_getCompareFunction(type_t type) {
    switch (type) {
        case TYPE_INT8: return (funcCompare_t) compare_int8;
        case TYPE_INT16: return (funcCompare_t) compare_int16;
        case TYPE_INT32: return (funcCompare_t) compare_int32;
        case TYPE_INT64: return (funcCompare_t) compare_int64;
        case TYPE_FLOAT: return (funcCompare_t) compare_float;
        case TYPE_DOUBLE64: return (funcCompare_t) compare_double64;
        case TYPE_DOUBLE80: return (funcCompare_t) compare_double80;
        case TYPE_CHARACTER: return (funcCompare_t) compare_character;
        case TYPE_CHAR_SEQUENCE: return (funcCompare_t) compare_charSequence;
        case TYPE_STRING: return (funcCompare_t) String_compare;
        case TYPE_LIST: return (funcCompare_t) List_compare;
        case TYPE_ARRAY: return (funcCompare_t) Array_compare;
        case TYPE_BIT_ARRAY: return (funcCompare_t) BitArray_compare;
        case TYPE_TUPLE: return (funcCompare_t) Tuple_compare;
        case TYPE_HASH_MAP: return (funcCompare_t) HashMap_compare;
        case TYPE_HASH_SET: return (funcCompare_t) HashSet_compare;
        case TYPE_ARBITRARY: return (funcCompare_t) compare_pointer;
        default: {
            int32_t idx = (int32_t) type - TYPE_ARBITRARY - 1;
            return (idx >= 0 && idx < registeredTypes_size) ? registeredTypes[idx]._compare_ : NULL;
        };
    }
}


funcHash_t type_getHashFunction(type_t type) {
    switch (type) {
        case TYPE_INT8: return (funcHash_t) hash_int8;
        case TYPE_INT16: return (funcHash_t) hash_int16;
        case TYPE_INT32: return (funcHash_t) hash_int32;
        case TYPE_INT64: return (funcHash_t) hash_int64;
        case TYPE_FLOAT: return (funcHash_t) hash_float;
        case TYPE_DOUBLE64: return (funcHash_t) hash_double64;
        case TYPE_DOUBLE80: return (funcHash_t) hash_double80;
        case TYPE_CHARACTER: return (funcHash_t) hash_character;
        case TYPE_CHAR_SEQUENCE: return (funcHash_t) hash_charSequence;
        case TYPE_STRING: return (funcHash_t) String_hash;
        case TYPE_TUPLE: return (funcHash_t) Tuple_hash;
        case TYPE_ARBITRARY: return (funcHash_t) hash_pointer;
        default: {
            int32_t idx = (int32_t) type - TYPE_ARBITRARY - 1;
            return (idx >= 0 && idx < registeredTypes_size) ? registeredTypes[idx]._hash_ : NULL;
        };
    }
}


void __type_register__(type_t* type, funcClone_t cloneFunction, funcDelete_t deleteFunction, funcCompare_t compareFunction, funcHash_t hashFunction) {
    if (type == NULL) {
        fputs("ERROR: 'type' reference must be non-NULL.\n", stderr);
        free(registeredTypes);
        exit(1);
    }

    if (cloneFunction == NULL) {
        fputs("ERROR: 'cloneFunction' must be non-NULL.\n", stderr);
        free(registeredTypes);
        exit(1);
    }

    if (deleteFunction == NULL) {
        fputs("ERROR: 'deleteFunction' must be non-NULL.\n", stderr);
        free(registeredTypes);
        exit(1);
    }
    
    if (registeredTypes_size >= registeredTypes_capacity) {
        if (!reallocate((void**) &registeredTypes, (size_t) (registeredTypes_capacity + 8) * sizeof(registeredType_t))) {
            perror("TYPE_REGISTER");
            free(registeredTypes);
            exit(1);
        }

        registeredTypes_capacity += 8;
    }

    registeredTypes[registeredTypes_size]._clone_ = cloneFunction;
    registeredTypes[registeredTypes_size]._delete_ = deleteFunction;
    registeredTypes[registeredTypes_size]._compare_ = compareFunction;
    registeredTypes[registeredTypes_size]._hash_ = hashFunction;
    registeredTypes_size++;
    *type = TYPE_ARBITRARY + registeredTypes_size;
}


EXECUTE_AFTER_MAIN(delete_registered_types) {
    free(registeredTypes);
}