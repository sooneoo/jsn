#include "jsn/jsn.h"

#include <ctype.h>
#include <stdio.h>


typedef struct {
    JsnDoc super;
    int32_t sp;
    size_t index;
} Jsn_Parser;


static inline void jsn_parser_advance(Jsn_Parser * parser) {
    parser->index ++;
}


static inline int jsn_parser_char(Jsn_Parser * parser) {
    return parser->super.c_str[parser->index];
}


static Jsn * jsn_parser_allocate(Jsn_Parser * parser) {
    if(parser->super.size >= parser->super.capacity) {
        parser->super.capacity += 64;
        Jsn * arr = resize(parser->super.alloc, parser->super.arr, parser->super.capacity * sizeof(Jsn));
        
        if(arr != NULL) {
            parser->super.arr = arr;
        } else {
            return NULL;
        }
    }

    return &parser->super.arr[parser->super.size++];
}


static inline Jsn_Err jsn_parse_string(Jsn_Parser * parser) {
    Jsn * jsn_str = jsn_parser_allocate(parser);

    if(jsn_str == NULL) {
        return Jsn_Err_Allocation;
    }
    
    jsn_parser_advance(parser);

    *jsn_str = (Jsn) {
        .ID = Jsn_ID_String
        , .start = parser->index
        , .parent = parser->sp
    };

    while(jsn_parser_char(parser) != '"' && jsn_parser_char(parser) != '\0') {
        if(jsn_parser_char(parser) == '\\') {
            jsn_parser_advance(parser);
        }
        jsn_parser_advance(parser);
    }

    jsn_str->end = parser->index;
    jsn_str->next = parser->super.size;

    jsn_parser_advance(parser);

    return Jsn_Err_NoError;
}


static inline Jsn_Err jsn_parse_number(Jsn_Parser * parser) {
    Jsn * jsn_num = jsn_parser_allocate(parser);

    *jsn_num = (Jsn) {
        .ID = Jsn_ID_Number
        , .start = parser->index
        , .parent = parser->sp
    };

    if(jsn_parser_char(parser) == '+' || jsn_parser_char(parser) == '-') {
        jsn_parser_advance(parser);
    }

    while((isdigit(jsn_parser_char(parser))
            || jsn_parser_char(parser) == '.' 
            || tolower(jsn_parser_char(parser)) == 'e')
                && jsn_parser_char(parser) != '\0') {
        jsn_parser_advance(parser);
    }

    jsn_num->end = parser->index;
    jsn_num->next = parser->super.size;

    return Jsn_Err_NoError;
}


#include <string.h>


static inline Jsn_Err jsn_parse_keyword(Jsn_Parser * parser) {
    Jsn * jsn_keyword = jsn_parser_allocate(parser);

    if(strncmp(parser->super.c_str + parser->index, "true", 4) == 0) {
        *jsn_keyword = (Jsn) {
            .ID = Jsn_ID_Bool
            , .start = parser->index
            , .end = parser->index + 4
            , .next = parser->super.size
            , .parent = parser->sp
        };
        parser->index += 4;
    } else if(strncmp(parser->super.c_str + parser->index, "false", 5) == 0) {
        *jsn_keyword = (Jsn) {
            .ID = Jsn_ID_Bool
            , .start = parser->index
            , .end = parser->index + 5
            , .next = parser->super.size
            , .parent = parser->sp
        };

        parser->index += 5;
    } else if(strncmp(parser->super.c_str + parser->index, "null", 4) == 0) {
        *jsn_keyword = (Jsn) {
            .ID = Jsn_ID_Null
            , .start = parser->index
            , .end = parser->index + 4
            , .next = parser->super.size
            , .parent = parser->sp
        };

        parser->index += 4;
    } else {
        return Jsn_Err_Syntax;
    } 

    return Jsn_Err_NoError;
}


static inline void jsn_parse_struct(Jsn_Parser * parser, Jsn_ID ID) {
    Jsn * jsn_list = jsn_parser_allocate(parser);

    *jsn_list = (Jsn) {
        .ID = ID
        , .start = parser->index
        , .parent = parser->sp
    };

    parser->sp = parser->super.size - 1; 

    // skip open bracket
    jsn_parser_advance(parser);
}


static Jsn_Err jsn_parse(Jsn_Parser * parser) {
    Jsn_Err status = Jsn_Err_NoError;

    while(jsn_parser_char(parser) != '\0') {
        if(isspace(jsn_parser_char(parser)) 
                || jsn_parser_char(parser) == ':' || jsn_parser_char(parser) == ',') {
            jsn_parser_advance(parser);
        } else if(jsn_parser_char(parser) == '"') {
            if((status = jsn_parse_string(parser)) != Jsn_Err_NoError) {
                break;
            }
        } else if(isdigit(jsn_parser_char(parser)) || jsn_parser_char(parser) == '-' 
                || jsn_parser_char(parser) == '+' || jsn_parser_char(parser) == 'e') {
            if((status = jsn_parse_number(parser)) != Jsn_Err_NoError) {
                break;
            }
        } else if(isalpha(jsn_parser_char(parser))) {
            if((status = jsn_parse_keyword(parser)) != Jsn_Err_NoError) {
                break;
            } 
        } else if(jsn_parser_char(parser) == '[') {
            jsn_parse_struct(parser, Jsn_ID_List);
        } else if(jsn_parser_char(parser) == '{') {
            jsn_parse_struct(parser, Jsn_ID_Object);
        } else if(jsn_parser_char(parser) == ']' || jsn_parser_char(parser) == '}' ) {
            parser->super.arr[parser->sp].end = parser->index + 1;
            parser->super.arr[parser->sp].next = parser->super.size;
            parser->sp = parser->super.arr[parser->sp].parent;
            jsn_parser_advance(parser);
        } else { 
            return Jsn_Err_Syntax; 
        }
    }

    return status;
}


Eth_JsnDoc jsn_doc_deserialize(Alloc * alloc, char * c_str) {
    Jsn_Parser parser = {
        .super = {
            .alloc = alloc
            , .c_str = c_str
        }
        , .sp = -1
    };

    Jsn_Err err_status;
    
    if((err_status = jsn_parse(&parser)) == Jsn_Err_NoError) {
        return (Eth_JsnDoc) {.is_error = false, .doc = parser.super};
    } else {
        return (Eth_JsnDoc) {.is_error = true, .error = err_status};
    }
}


JsnDoc jsn_doc_lookup(JsnDoc *doc, size_t key_length, const char *key) {
    size_t end = doc->arr[0].next;
    for (size_t i =  1; i < doc->size; i += 2) {
        size_t obj_key_length = doc->arr[i].end - doc->arr[i].start;
        if (obj_key_length == key_length && strncmp(doc->c_str + doc->arr[i].start, key, obj_key_length) == 0) {
            return (JsnDoc) {
                .size = doc->arr[i+1].next - i
                , .c_str = doc->c_str
                , .arr = &doc->arr[i + 1]
            };
        }
    }
    
    return (JsnDoc) {0};
}


JsnDoc jsn_doc_at(JsnDoc *doc, const char *path) {
    JsnDoc current = *doc;
    const char *ptr = path;

    while (*ptr != '\0') {
        while (*ptr == '/') { 
            ptr++;

            if (*ptr == '\0') {
                break;
            }
        }

        const char *next_slash = strchr(ptr, '/');
        size_t key_len = next_slash ? (size_t)(next_slash - ptr) : strlen(ptr);

        current = jsn_doc_lookup(&current, key_len, ptr);

        if (current.arr == NULL) {
            return (JsnDoc){0};
        }

        ptr += key_len;
    }

    return current;
}


void jsn_doc_finalize(JsnDoc * self) {
    if(self != NULL && self->alloc != NULL) {
        delete(self->alloc, self->arr);
    }
}


