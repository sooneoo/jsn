#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <alloc/stack.h>


#include "jsn/jsn.h"


#define VIRTUAL_HEAP_SIZE 1024u * 1024u * 100u 
static char virtual_heap[VIRTUAL_HEAP_SIZE];

int main(void) {
    with(alloc_stack_new(VIRTUAL_HEAP_SIZE, virtual_heap), alloc, {
        FILE * f = fopen("assets/example.json", "r");
        assert(f != NULL);

        fseek(f, 0L, SEEK_END);
        size_t file_size = ftell(f);
        fseek(f, 0L, SEEK_SET);
        
        char * jsn_string = new(alloc, sizeof(char) * (file_size + 1));
        fread(jsn_string, sizeof(char), file_size, f);
        fclose(f);
     
        Eth_JsnDoc eth_jsn = jsn_doc_deserialize(alloc, jsn_string);

        if(eth_jsn.is_error == false) {
            JsnDoc doc = eth_jsn.doc;
            printf("%ld\n", doc.size);
    
            JsnDoc obj = jsn_doc_at(&doc, "detaily/mesto");
            assert(obj.arr != NULL);
            printf("%.*s\n", obj.arr[0].end - obj.arr[0].start, &obj.c_str[obj.arr[0].start]);

/*
            for (size_t i = 0; i < doc.size; i++) {
                //printf("%ld %.*s\n",i,  doc.arr[i].end - doc.arr[i].start, &doc.c_str[doc.arr[i].start]);
                
                if (strncmp(&jsn_string[doc.arr[i].start], "uzivatel", doc.arr[i].end - doc.arr[i].start) == 0) {
                    // Hodnota je hned následující token (t[i+1])
                    printf("- Jméno: %.*s\n", doc.arr[i+1].end - doc.arr[i+1].start, jsn_string + doc.arr[i+1].start);
                    i++; // Přeskočíme hodnotu
                } else if (strncmp(&jsn_string[doc.arr[i].start], "aktivni", doc.arr[i].end - doc.arr[i].start) == 0) {
                    printf("- Aktivní: %.*s\n", doc.arr[i+1].end - doc.arr[i+1].start, jsn_string + doc.arr[i+1].start);
                    i++;
                } else if (strncmp(&jsn_string[doc.arr[i].start], "detaily", doc.arr[i].end - doc.arr[i].start) == 0) {
                    // Zde je hodnotou OBJEKT. Pokud ho chceme jen potvrdit:
                    printf("- Detaily: (vnořený objekt se % d prvky)\n", (doc.arr[i+1].next - i - 1) /2);
                    printf("%ld %.*s\n",i,  doc.arr[i].end - doc.arr[i].start, &doc.c_str[doc.arr[i].start]);
                    
                    // Pokud chceme vnořený objekt přeskočit a hledat dál v hlavním:
                    // i++; // posun na objekt
                    // i += count_tokens_to_skip(&t[i]); // funkce popsaná v minulé odpovědi
                    i++; 
                }
            }
*/
        } else {
            fprintf(stderr, "jsn parsing error: %d\n", eth_jsn.error);
        }

        printf("allocated: %fMiB\n", ALLOC_STACK(alloc)->size/1024.0/1024.0);
    });

    printf("program exit..\n");
    return EXIT_SUCCESS;
}


