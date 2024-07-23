#include "string.h"
#include "stdio.h"
#include "stdlib.h"

char* parse_token_from_http_response(const char *http_response) {
    const char *token_key = "\"token\":\"";
    size_t token_key_len = strlen(token_key);
    size_t len = strlen(http_response);
    
    // Search for the token_key in the response
    char *token_start = strstr(http_response, token_key);
    if (!token_start) {
        // Token key not found
        return NULL;
    }
    
    // Move past the token_key to start of token value
    token_start += token_key_len;
    
    // Find the end of the token value
    char *token_end = strchr(token_start, '\"');
    if (!token_end) {
        // No closing quote found
        return NULL;
    }
    
    // Calculate the length of the token
    size_t token_length = token_end - token_start;
    
    // Allocate memory for the token
    char *token = (char*) malloc(token_length + 1);
    if (!token) {
        // Memory allocation failed
        return NULL;
    }
    
    // Copy the token value to the allocated memory
    strncpy(token, token_start, token_length);
    token[token_length] = '\0';  // Null-terminate the string
    
    return token;
}

int parse_layers_from_http_into_list_map(char *http_response, char **layer_list, 
    char **layer_ftype_list) {
    return 0;
}