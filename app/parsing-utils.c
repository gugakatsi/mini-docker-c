#include "string.h"
#include "stdio.h"
#include "stdlib.h"

char* parse_token_from_http_response(char *http_response) {
    int token_key_index = 0;
    int matched_key_indexes = 0; 
    const char *token_key = "\"token\":";

    int token_index = 0;
    size_t initial_token_size = strlen(http_response); // Initial size
    char *token = (char*) malloc(initial_token_size);
    size_t len = strlen(http_response);

    int parsing_token = -1;
    // statemachine way
    // - find keyword "token:" -> if chars math token_key [i] 
    // - start new state append
    // - if (key == "") break loop and return value;
    // printf("Size %i\n", 7 == (int) strlen(token_key));

    for (size_t i = 0; i < len; i++) {
        char curr_char = http_response[i];
        if ( // Match chars and increasing
            parsing_token == -1 &&
            http_response[i] == token_key[token_key_index] 
        ) {
            matched_key_indexes++;
            token_key_index++;
            if (matched_key_indexes == (int) strlen(token_key)) {
                parsing_token = 1;
                continue;
                // printf("Matched at str pos %i\n", i);
            }
        } else if ( // Failed to match cars -> reseting matching params
            parsing_token == -1 &&
            http_response[i] != token_key[token_key_index] &&
            token_key_index > 0
        ) {
            matched_key_indexes = 0;
            token_key_index = 0;
        }

        if (parsing_token == 1 && http_response[i] != '\"') {
            printf("token index: %i", token_index);
            token[token_index] = http_response[i];
            token_index++;
        } else if (parsing_token == 1 && http_response[i] == '\"') {
            token[token_index] = '\0';
            return token;
        }
    }

    return NULL;
}

int parse_layers_from_http_into_list_map(char *http_response, char **layer_list, 
    char **layer_ftype_list) {
    return 0;
}