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

// static size_t write_to_disk_callback() {}

// Write callback function to save data to a file
size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream) {
    size_t written = fwrite(ptr, size, nmemb, stream);
    return written;
}

// Function to download a Docker blob file
int download_file(const char *url, const char *token, const char *output_file) {
    CURL *curl;
    FILE *fp;
    CURLcode res;

    // Initialize libcurl
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (curl) {
        // Set the URL
        curl_easy_setopt(curl, CURLOPT_URL, url);

        // Set the Authorization header
        struct curl_slist *headers = NULL;
        char auth_header[4096];
        snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", token);
        headers = curl_slist_append(headers, auth_header);
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        // Open the file to save the blob
        fp = fopen(output_file, "wb");
        if (fp == NULL) {
            fprintf(stderr, "Failed to open file %s for writing\n", output_file);
            curl_easy_cleanup(curl);
            curl_global_cleanup();
            return 1;
        }

        // Enable verbose output for debugging
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        // curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

        // Set the write callback function
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);

        // Perform the request
        res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            fprintf(stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
            fclose(fp);
            curl_easy_cleanup(curl);
            curl_global_cleanup();
            return 1;
        }

        // Clean up
        fclose(fp);
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
    }

    // Clean up libcurl
    curl_global_cleanup();

    return 0;
}

struct MemoryStruct {
    char *memory;
    size_t size;
};

static size_t WriteMemoryCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct MemoryStruct *mem = (struct MemoryStruct *)userp;

    char *ptr = realloc(mem->memory, mem->size + realsize + 1);
    if(ptr == NULL) {
        printf("not enough memory (realloc returned NULL)\n");
        return 0;
    }

    mem->memory = ptr;
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;

    return realsize;
}

char* fetch_http_response(const char *url, const char *accept_content, const char *token) {
    CURL *curl_handle;
    CURLcode res;
    struct MemoryStruct chunk;
    struct curl_slist *headers = NULL;
    char auth_header[4096];

    chunk.memory = malloc(1);  // initial allocation
    chunk.size = 0;

    if (!chunk.memory) {
        fprintf(stderr, "not enough memory (initial malloc failed)\n");
        return NULL;
    }

    curl_global_init(CURL_GLOBAL_ALL);
    curl_handle = curl_easy_init();

    if(curl_handle) {
        if (token) {
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", token);
            headers = curl_slist_append(headers, auth_header);
            // printf("Using Authorization Header: %s\n", auth_header);
        }
        if (accept_content) {
            char accept_header[256]; // Renamed to avoid shadowing
            snprintf(accept_header, sizeof(accept_header), "Accept: %s", accept_content);
            headers = curl_slist_append(headers, accept_header);
        }
        if (token || accept_content) { 
            curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, headers); 
        }
        
        curl_easy_setopt(curl_handle, CURLOPT_URL, url);
        // printf("REQ URL SENT %s\n\n", url);
        curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "curl/7.88.1");
        curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, (void *)&chunk);
        // curl_easy_setopt(curl_handle, CURLOPT_VERBOSE, 1L); // Enable verbose output for debugging

        res = curl_easy_perform(curl_handle);

        if(res != CURLE_OK) {
            fprintf(stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
            free(chunk.memory);
            chunk.memory = NULL;
        } else {
            // printf("Response Received:\n%s\n", chunk.memory);
        }

        curl_easy_cleanup(curl_handle);
        curl_slist_free_all(headers);
    } else {
        fprintf(stderr, "Error initializing curl\n");
    }

    curl_global_cleanup();

    return chunk.memory;
}