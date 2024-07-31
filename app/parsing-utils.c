#include "parsing-utils.h"
#include "archive-utils.h"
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

// Example media type: 'application/vnd.docker.image.rootfs.diff.tar.gzip'
const char* get_tar_type(const char *media_type) {
    size_t len = strlen(media_type);

    // Check if the media type ends with ".tar.gzip"
    if (len >= 9 && strcmp(media_type + len - 9, ".tar.gzip") == 0) {
        return UNARCHIVE_TAR_GZIP;
    }
    // Check if the media type ends with ".tar"
    else if (len >= 4 && strcmp(media_type + len - 4, ".tar") == 0) {
        return UNARCHIVE_TAR;
    }
    // Return NULL if neither condition is met
    else {
        return NULL;
    }
}


// int parse_layers_from_http_into_list_map(char *http_response, char **layer_list, 
//     char **layer_ftype_list) {

//     // 1. Find layers key in string -> Change state
//     // 2. Find Array bracket opening -> Change state
//     // 3. Start loop -> init array index 0
//     // 4. For each in loop ->
//     //      1. For each '{' change state
//     //      2. Find and collect digest sha -> int find_and_collect_digest(char* digest)
//     //      3. jump to position returned by find_and_coll()
//     //      4. if there is no more '{' and there is end of array ']' -> break the loop and retur value 1;

//     return 0;
// }

int parse_layers_from_http_into_list_map(char *http_response, char **layer_list, char **layer_ftype_list) {
    const char *layers_key = "\"layers\":";
    char *layers_pos = strstr(http_response, layers_key);
    if (!layers_pos) {
        fprintf(stderr, "error: layers key not found\n");
        return -1;
    }
    
    layers_pos += strlen(layers_key);

    // Find the opening bracket of the array
    char *array_start = strchr(layers_pos, '[');
    if (!array_start) {
        fprintf(stderr, "error: layers array not found\n");
        return -1;
    }
    
    char *array_end = strchr(array_start, ']');
    if (!array_end) {
        fprintf(stderr, "error: layers array not closed\n");
        return -1;
    }

    // Initialize indices for the arrays
    int layer_index = 0;
    char *layer_pos = array_start;

    while (layer_pos < array_end && layer_index < MAX_LAYERS) {
        // Find the start of the next layer object
        char *layer_start = strchr(layer_pos, '{');
        if (!layer_start || layer_start > array_end) {
            break;
        }

        // Find the end of the current layer object
        char *layer_end = strchr(layer_start, '}');
        if (!layer_end || layer_end > array_end) {
            break;
        }

        // Find the digest and mediaType within the current layer object
        char *digest_key = "\"digest\":";
        char *mediaType_key = "\"mediaType\":";

        char *digest_pos = strstr(layer_start, digest_key);
        char *mediaType_pos = strstr(layer_start, mediaType_key);

        if (digest_pos && mediaType_pos && digest_pos < layer_end && mediaType_pos < layer_end) {
            // Extract digest
            digest_pos += strlen(digest_key);
            while (*digest_pos != '"' && digest_pos < layer_end) digest_pos++;
            char *digest_start = ++digest_pos;  // Skip the opening quote
            while (*digest_pos != '"' && digest_pos < layer_end) digest_pos++;
            *digest_pos = '\0';

            // Extract mediaType
            mediaType_pos += strlen(mediaType_key);
            while (*mediaType_pos != '"' && mediaType_pos < layer_end) mediaType_pos++;
            char *mediaType_start = ++mediaType_pos;  // Skip the opening quote
            while (*mediaType_pos != '"' && mediaType_pos < layer_end) mediaType_pos++;
            *mediaType_pos = '\0';

            // Copy values into arrays
            layer_list[layer_index] = strdup(digest_start);
            layer_ftype_list[layer_index] = strdup(mediaType_start);
            layer_index++;
        }

        // Move to the next layer object
        layer_pos = layer_end + 1;
    }

    return 0;
}