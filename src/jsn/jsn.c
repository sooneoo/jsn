#include "jsn/jsn.h"

#include <ctype.h>
#include <stdio.h>


typedef struct {
    JsonDoc super;
    int32_t sp;
    size_t index;
} Json_Parser;


static inline void json_parser_advance(Json_Parser * parser) {
    parser->index ++;
}


static inline int json_parser_char(Json_Parser * parser) {
    return parser->super.c_str[parser->index];
}


static Json * json_parser_allocate(Json_Parser * parser) {
    if(parser->super.size >= parser->super.capacity) {
        parser->super.capacity += 64;
        Json * arr = resize(parser->super.alloc, parser->super.arr, parser->super.capacity * sizeof(Json));
        
        if(arr != NULL) {
            parser->super.arr = arr;
        } else {
            return NULL;
        }
    }

    return &parser->super.arr[parser->super.size++];
}


static inline Json_Err json_parse_string(Json_Parser * parser) {
    Json * json_str = json_parser_allocate(parser);

    if(json_str == NULL) {
        return Json_Err_Allocation;
    }
    
    json_parser_advance(parser);

    *json_str = (Json) {
        .ID = Json_ID_String
        , .start = parser->index
        , .parent = parser->sp
    };

    while(json_parser_char(parser) != '"' && json_parser_char(parser) != '\0') {
        if(json_parser_char(parser) == '\\') {
            json_parser_advance(parser);
        }
        json_parser_advance(parser);
    }

    json_str->end = parser->index;
    json_str->next = parser->super.size;

    json_parser_advance(parser);

    return Json_Err_NoError;
}


static inline Json_Err json_parse_number(Json_Parser * parser) {
    Json * json_num = json_parser_allocate(parser);

    *json_num = (Json) {
        .ID = Json_ID_Number
        , .start = parser->index
        , .parent = parser->sp
    };

    if(json_parser_char(parser) == '+' || json_parser_char(parser) == '-') {
        json_parser_advance(parser);
    }

    while((isdigit(json_parser_char(parser))
            || json_parser_char(parser) == '.' 
            || tolower(json_parser_char(parser)) == 'e')
                && json_parser_char(parser) != '\0') {
        json_parser_advance(parser);
    }

    json_num->end = parser->index;
    json_num->next = parser->super.size;

    return Json_Err_NoError;
}


#include <string.h>


static inline Json_Err json_parse_keyword(Json_Parser * parser) {
    Json * json_keyword = json_parser_allocate(parser);

    if(strncmp(parser->super.c_str + parser->index, "true", 4) == 0) {
        *json_keyword = (Json) {
            .ID = Json_ID_Bool
            , .start = parser->index
            , .end = parser->index + 4
            , .next = parser->super.size
            , .parent = parser->sp
        };
        parser->index += 4;
    } else if(strncmp(parser->super.c_str + parser->index, "false", 5) == 0) {
        *json_keyword = (Json) {
            .ID = Json_ID_Bool
            , .start = parser->index
            , .end = parser->index + 5
            , .next = parser->super.size
            , .parent = parser->sp
        };

        parser->index += 5;
    } else if(strncmp(parser->super.c_str + parser->index, "null", 4) == 0) {
        *json_keyword = (Json) {
            .ID = Json_ID_Null
            , .start = parser->index
            , .end = parser->index + 4
            , .next = parser->super.size
            , .parent = parser->sp
        };

        parser->index += 4;
    } else {
        return Json_Err_Syntax;
    } 

    return Json_Err_NoError;
}


static inline void json_parse_struct(Json_Parser * parser, Json_ID ID) {
    Json * json_list = json_parser_allocate(parser);

    *json_list = (Json) {
        .ID = ID
        , .start = parser->index
        , .parent = parser->sp
    };

    parser->sp = parser->super.size - 1; 

    // skip open bracket
    json_parser_advance(parser);
}


static Json_Err json_parse(Json_Parser * parser) {
    Json_Err status = Json_Err_NoError;

    while(json_parser_char(parser) != '\0') {
        if(isspace(json_parser_char(parser)) 
                || json_parser_char(parser) == ':' || json_parser_char(parser) == ',') {
            json_parser_advance(parser);
        } else if(json_parser_char(parser) == '"') {
            if((status = json_parse_string(parser)) != Json_Err_NoError) {
                break;
            }
        } else if(isdigit(json_parser_char(parser)) || json_parser_char(parser) == '-' 
                || json_parser_char(parser) == '+' || json_parser_char(parser) == 'e') {
            if((status = json_parse_number(parser)) != Json_Err_NoError) {
                break;
            }
        } else if(isalpha(json_parser_char(parser))) {
            if((status = json_parse_keyword(parser)) != Json_Err_NoError) {
                break;
            } 
        } else if(json_parser_char(parser) == '[') {
            json_parse_struct(parser, Json_ID_List);
        } else if(json_parser_char(parser) == '{') {
            json_parse_struct(parser, Json_ID_Object);
        } else if(json_parser_char(parser) == ']' || json_parser_char(parser) == '}' ) {
            parser->super.arr[parser->sp].end = parser->index + 1;
            parser->super.arr[parser->sp].next = parser->super.size - 1;
            parser->sp = parser->super.arr[parser->sp].parent;
            json_parser_advance(parser);
        }
    }

    return status;
}


Eth_JsonDoc json_doc_deserialize(Alloc * alloc, char * c_str) {
    Json_Parser parser = {
        .super = {
            .alloc = alloc
            , .c_str = c_str
        }
        , .sp = -1
    };

    Json_Err err_status;
    
    if((err_status = json_parse(&parser)) == Json_Err_NoError) {
        return (Eth_JsonDoc) {.is_error = false, .doc = parser.super};
    } else {
        return (Eth_JsonDoc) {.is_error = true, .error = err_status};
    }
}


JsonDoc json_doc_at(JsonDoc *doc, size_t object_index, const char *key) {
    if(doc->arr[object_index].ID == Json_ID_Object) {
        size_t end = doc->arr[object_index].next;
        size_t key_length = strlen(key);

        for (size_t i = object_index + 1; i < end && i < doc->size; i = doc->arr[i + 1].next) {
            size_t obj_key_length = doc->arr[i].end - doc->arr[i].start;

            if (obj_key_length == key_length && strncmp(doc->c_str + doc->arr[i].start, key, obj_key_length) == 0) {
                return (JsonDoc) {
                    .size = doc->arr[i+1].next - i - 1
                    , .c_str = doc->c_str + doc->arr[i+1].start
                    , .arr = &doc->arr[i + 1]
                };
            }
        }
    }

    return (JsonDoc) {0};
}


void json_doc_finalize(JsonDoc * self) {
    if(self != NULL && self->alloc != NULL) {
        delete(self->alloc, self->arr);
    }
}


