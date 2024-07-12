#include "string.h"
#include "stdio.h"

char* parse_token_from_http_response(char *http_response) {
    // FIXME
    size_t len = strlen(http_response);
    printf("Parsing token from response of length %zu\n", len);
    for (size_t i = 0; i < len; i++) {
        printf("Token Res at %zu = %c\n", i, http_response[i]);
    }
    return "TOKEN";
}

int parse_layers_from_http_into_list_map(char *http_response, char **layer_list, 
    char **layer_ftype_list) {
    return 0;
}