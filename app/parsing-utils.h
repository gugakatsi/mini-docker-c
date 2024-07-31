#ifndef PARSE_LAYERS_H
#define PARSE_LAYERS_H

#define MAX_LAYERS 10
#define MAX_DIGEST_LENGTH 100
#define MAX_MEDIA_TYPE_LENGTH 100

char* parse_token_from_http_response(const char *http_response);

int parse_layers_from_http_into_list_map(char *http_response, char **layer_list, char **layer_ftype_list);

const char* get_tar_type(const char *media_type);

#endif // PARSE_LAYERS_H