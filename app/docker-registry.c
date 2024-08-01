#include "docker-registry.h"
#include "docker-registry-env.h"
#include "http.h"
#include "archive-utils.h"
#include "parsing-utils.h"

#include <curl/curl.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

char* authorize(char* image, char **permissions) {
    // 1. Get auth url + permissions
    // 2. Fetch 
    // 3. parse token
    // 4. return token or NULL
    char* auth_url = get_auth_url_for(DEFAULT_SERVICE, image);
    char* auth_res = fetch_http_response(auth_url, NULL, NULL);

    if (auth_res == NULL) {
        exit(errno);
    }

    char* auth_token = parse_token_from_http_response(auth_res);
    return auth_token;
}

int fetch_image_manifest(char* image, 
    char* image_version, 
    char *auth_token,
    char **layer_list, 
    char **layer_ftype_list
) {
    // 1. Get manifest url
    // 2. Fetch
    // 3. Parse into layers/types
    // 4. Return pointers or take args of lists
    char* manifest_url = get_manifest_url_for(image, image_version);
    char* image_manifest_res = fetch_http_response(
        manifest_url, "application/vnd.docker.distribution.manifest.v2+json", auth_token);

    if (image_manifest_res == NULL) {
        exit(errno);
    }

    // printf("Image manifest %s", image_manifest_res);
    if (parse_layers_from_http_into_list_map(image_manifest_res, layer_list, layer_ftype_list) == 0) {
        printf("Layers:\n");
        // for (int i = 0; i < MAX_LAYERS && layer_list[i] != NULL; i++) {
        //     printf("Digest: %s, MediaType: %s\n", layer_list[i], get_tar_type(layer_ftype_list[i]));
        // }
        printf("Returning 0\n");
        return 0;
    }
    
    return -1;
}

int download_image_layers(char *image, char **layers, char **layer_types, char *dir, char *token) {
    printf("\n\n Downloaiding...\n\n");
    // 1. Iterate 
    // 2.   Get layer url
    // 3.   Fetch layer blob
    // 4.   Save on disk <filename> 
    for (int i = 0; i < MAX_LAYERS && layers[i] != NULL; i++) {
        printf("Index %i\n layer\n", i);
        printf("trieng\n");

        // if (!layers[i]) {
        //     printf("No more layers to fetch\n");
        //     break;
        // };

        printf("SHA <%s>\n", layers[i]);

        char *sha_ex = layers[i];
        char *blob_url = get_manifest_layer_url_for(image, sha_ex);
        download_file(
            blob_url, 
            token, 
            sha_ex
        );

        FILE *file = fopen(sha_ex, "rb");
        if (file == NULL) {
            perror("Error opening file");
            continue;
        }

        fseek(file, 0, SEEK_END);
        long file_size = ftell(file);
        fclose(file);

        if (file_size <= 0) {
            fprintf(stderr, "File %s is empty or error occurred during download\n", sha_ex);
            continue;  // or break if you want to stop on failure
        }

        printf("Successfully downloaded file: %s (Size: %ld bytes)\n", sha_ex, file_size);
    }

    printf("Probably did download all\n");
    return 0;
}

int extract_image_layers(char **layers, char **layer_types, char *dir) {
    // 1. Iterate
    // 2.   Get each file on disk 
    // 3.   Untar/Gzip each file according to - types
    printf("Extracting sha named\n");

    for (int i = 0; i < MAX_LAYERS && layers[i] != NULL; i++) {
        char *sha_ex = layers[i];
        untar_uncompress_into(sha_ex, get_tar_type(layer_types[i]));
    }
}