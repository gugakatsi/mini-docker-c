#include "http.h"
#include <curl/curl.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

int init_curl_globally() {
    curl_global_init(CURL_GLOBAL_ALL);
    return 0;
}

int cleanup_curl_globally() {
    curl_global_cleanup();
    return 0;
}

static size_t write_callback(void *data, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    char *response = *((char **)userp);
    size_t old_length = response ? strlen(response) : 0;
    response = realloc(response, old_length + realsize + 1);
    if (response == NULL) {
        fprintf(stderr, "Not enough memory (realloc returned NULL)\n");
        return 0;
    }
    memcpy(&(response[old_length]), data, realsize);
    response[old_length + realsize] = '\0';
    *((char **)userp) = response;
    return realsize;
}

char* post_req_to_url(CURL *curl, char *url, char* post_fields, char* token) {
    curl = curl_easy_init();
    if (curl) {
        struct curl_slist *headers = NULL;
        char bearer_token[4096];
        char *response = NULL;

        curl_easy_setopt(curl, CURLOPT_URL, url);
        if (token) {
            char bearer_token[4096];
            snprintf(bearer_token, sizeof(bearer_token), "Authorization: Bearer %s", token);

            // Append the complete header string
            headers = curl_slist_append(headers, bearer_token);

            // Set other required headers if needed
            headers = curl_slist_append(headers, "Content-Type: application/json");
            headers = curl_slist_append(headers, "Accept: application/vnd.docker.distribution.manifest.v2+json");

            // Set the custom headers for the request
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        }
        if (post_fields != NULL) {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_fields);
            printf("Post fields: %s\n", post_fields);  // Debug output
        }
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

        CURLcode res = curl_easy_perform(curl);

        char *effective_url;
        curl_easy_getinfo(curl, CURLINFO_EFFECTIVE_URL, &effective_url);
        printf("Final URL: %s\n", effective_url);
        
        if (res != CURLE_OK) {
            fprintf(stderr, "curl_easy_perform() failed: %s\n",
              curl_easy_strerror(res));   
            if (headers) curl_slist_free_all(headers);
            curl_easy_cleanup(curl);
            free(response);
            return NULL;
        }

        // printf("Res from post: %s\n", response ? response : "No response");

        if (headers) curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        return response;
    }


    curl_easy_cleanup(curl);
    return NULL;
}

char* get_req_to_url(char *url) {}

static size_t write_to_disk_callback(char *data, size_t n, size_t l, int *left) {}

#define MAX_PARALLEL 10
int download_files(char **layers, char *token) {
    return 0;
}