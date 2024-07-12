#define HTTP_T_POST = 'POST';
#define HTTP_T_GET = 'GET';

#include <curl/curl.h>

int init_curl_globally();

int cleanup_curl_globally();

char* post_req_to_url(CURL *curl, char *url, char* post_fields, char* token);

char* get_req_to_url(char *url);

int download_files(char **layers, char *token);