#define HTTP_T_POST = 'POST';
#define HTTP_T_GET = 'GET';

#include <curl/curl.h>

int init_curl_globally();

int cleanup_curl_globally();

char* fetch_http_response(const char *url, const char *accept_content, const char *token);

int download_file(const char *url, const char *token, const char *output_file);