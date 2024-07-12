#include "string.h"
#include "stdio.h"
#include "stdlib.h"

char* parse_token_from_http_response(const char *http_response) {
    int token_key_index = 0;
    int matched_key_indexes = 0; 
    const char *token_key = "\"token\":\"";
    size_t initial_token_size = 256; // Adjust this size as needed
    char *token = (char*) malloc(initial_token_size);
    size_t len = strlen(http_response);
    int parsing_token = -1;
    int token_index = 0;

    if (!token) {
        fprintf(stderr, "Memory allocation failed\n");
        return NULL;
    }

    for (size_t i = 0; i < len; i++) {
        char curr_char = http_response[i];

        if (parsing_token == -1 && curr_char == token_key[token_key_index]) {
            matched_key_indexes++;
            token_key_index++;
            if (matched_key_indexes == (int) strlen(token_key)) {
                parsing_token = 1;
                matched_key_indexes = 0;
                token_key_index = 0;
            }
        } else if (parsing_token == -1 && curr_char != token_key[token_key_index] && token_key_index > 0) {
            matched_key_indexes = 0;
            token_key_index = 0;
        } else if (parsing_token == 1 && curr_char != '\"') {
            if (token_index >= initial_token_size - 1) {
                initial_token_size *= 2;
                token = realloc(token, initial_token_size);
                if (!token) {
                    fprintf(stderr, "Memory reallocation failed\n");
                    return NULL;
                }
            }
            token[token_index++] = curr_char;
        } else if (parsing_token == 1 && curr_char == '\"' && token_index > 0) {
            token[token_index] = '\0';
            return token;
        }
    }

    free(token);
    return NULL;
}

int parse_layers_from_http_into_list_map(char *http_response, char **layer_list, 
    char **layer_ftype_list) {
    return 0;
}