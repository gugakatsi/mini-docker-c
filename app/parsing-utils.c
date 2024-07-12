#include "string.h"
#include "stdio.h"

char* parse_token_from_http_response(char *http_response) {
    // FIXME
    printf("Parsing token %i", sizeof(http_response));
    for (int i = 0; i < strlen(http_response); i++) {
        printf("Token Res at %i = %s", i, http_response[i]);
    }
    return "TOKEN";
}

int parse_layers_from_http_into_list_map(char *http_response, char **layer_list, 
    char **layer_ftype_list) {
    return 0;
}