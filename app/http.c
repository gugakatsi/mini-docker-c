#include "http.h"
#include <curl/curl.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

int init_curl_global(CURL *curl) {
    curl_global_init(CURL_GLOBAL_ALL);
}

int cleanup_curl_global() {
    curl_global_cleanup();
}

char* post__req_to_url(CURL *curl, char *url, char* post_fields, char* token) {
    curl = curl_easy_init();
    if (curl) {
        struct curl_slist *headers = NULL;
        char bearer_token[256];

        curl_easy_setopt(curl, CURLOPT_URL, url);
        if (post_fields != NULL) 
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_fields);
        if (token) {
            snprintf(bearer_token, sizeof(token), "Authorization: Bearer %s", token);
            headers = curl_slist_append(headers, "Content-Type: application/json");
            headers = curl_slist_append(headers, bearer_token);
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        }
        CURLcode *res = curl_easy_perform(curl);
        
        if (res != CURLE_OK) {
            fprintf(stderr, "curl_easy_perform() failed: %s\n",
              curl_easy_strerror(res));   
            exit(errno);
        }

        printf("Res from post %s", res);

        if (token) curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        return res;
    }

    curl_easy_cleanup(curl);
    exit(errno);
}

char* get_req_to_url(char *url) {}

static size_t write_to_disk_callback(char *data, size_t n, size_t l, int *left) {}

#define MAX_PARALLEL 10
int download_files(char **layers, char *token) {
    return 0;
}