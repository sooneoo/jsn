#ifndef _JSN_H_
#define _JSN_H_


typedef enum {
    Jsn_ID_Null
    , Jsn_ID_Number
    , Jsn_ID_String
    , Jsn_ID_Bool
    , Jsn_ID_List
    , Jsn_ID_Object
} Jsn_ID;


#include <stdint.h>


typedef struct {
    Jsn_ID ID;
    
    uint32_t start;
    uint32_t end;

    int32_t parent;
    int32_t next;
} Jsn;


#include <alloc/alloc.h>


typedef struct {
    Alloc * alloc;
    
    char * c_str;

    size_t capacity;
    size_t size;
    Jsn * arr;
} JsnDoc;


typedef enum  {
    Jsn_Err_NoError
    , Jsn_Err_Allocation
    , Jsn_Err_Syntax
} Jsn_Err;


#include <stdbool.h>


typedef struct {
    bool is_error;

    union {
        Jsn_Err error;
        JsnDoc doc;
    };
} Eth_JsnDoc;


Eth_JsnDoc jsn_doc_deserialize(Alloc * alloc, char * c_str);


JsnDoc jsn_doc_at(JsnDoc *doc, const char *key);


void jsn_doc_finalize(JsnDoc * self);


#endif


