#ifndef _JSN_H_
#define _JSN_H_


typedef enum {
    Json_ID_Null
    , Json_ID_Number
    , Json_ID_String
    , Json_ID_Bool
    , Json_ID_List
    , Json_ID_Object
} Json_ID;


#include <stdint.h>


typedef struct {
    Json_ID ID;
    
    uint32_t start;
    uint32_t end;

    int32_t parent;
    int32_t next;
} Json;


#include <alloc/alloc.h>


typedef struct {
    Alloc * alloc;
    
    char * c_str;

    size_t capacity;
    size_t size;
    Json * arr;
} JsonDoc;


typedef enum  {
    Json_Err_NoError
    , Json_Err_Allocation
    , Json_Err_Syntax
} Json_Err;


#include <stdbool.h>


typedef struct {
    bool is_error;

    union {
        Json_Err error;
        JsonDoc doc;
    };
} Eth_JsonDoc;


Eth_JsonDoc json_doc_deserialize(Alloc * alloc, char * c_str);


JsonDoc json_doc_at(JsonDoc *doc, size_t object_index, const char *key);


void json_doc_finalize(JsonDoc * self);


#endif


