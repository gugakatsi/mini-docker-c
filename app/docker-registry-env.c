#include "docker-registry-env.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Helper function to concatenate strings
char* concat(const char* s1, const char* s2, const char* s3, const char* s4) {
    char* result = malloc(strlen(s1) + strlen(s2) + strlen(s3) + strlen(s4) + 1);
    if (result == NULL) {
        perror("malloc failed");
        exit(EXIT_FAILURE);
    }
    strcpy(result, s1);
    strcat(result, s2);
    strcat(result, s3);
    strcat(result, s4);
    return result;
}

// example url: 'https://auth.docker.io/token?service=service & scope=repository:library/image_name:pull'
char* get_auth_url_for(char *service, char *image_name) {
    // char* url = concat(DOCKER_AUTH_URL, "?service=", service, "&scope=repository:library/");
    // char* final_url = concat(url, image_name, ":pull", "");
    // free(url);
    char* auth_url = concat(DOCKER_AUTH_URL, "?", get_auth_url_post_fields(service, image_name), "");
    // printf("auth url %s\n", auth_url);
    return auth_url;
}

char* get_auth_url_post_fields(char *service, char *image_name) {
    char* fields = concat("service=", service, "&scope=repository:library/", image_name);
    fields = concat(fields, ":pull", "", "");
    fields = concat(fields, "&client_id=", "codecrafters_gugakatsi", "");
    return fields;
}

// example url: 'https://registry.hub.docker.com/v2/library/image_name/manifests/latest'
char* get_manifest_url_for(char *image_name, char *image_version) {
    // printf("Manifest url %s\n", concat(DOCKER_HUB_URL, image_name, "/manifests/", image_version));
    return concat(DOCKER_HUB_URL, image_name, "/manifests/", image_version);
}

char* get_manifest_url_post_fields(char *image_name, char *token) {
    char* fields;
    return fields;
}

// example url: 'https://registry.hub.docker.com/v2/library/image_name/blobs/sha'
char* get_manifest_layer_url_for(char *image_name, char *sha) {
    return concat(DOCKER_HUB_URL, image_name, "/blobs/", sha);
}