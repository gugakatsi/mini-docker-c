#ifndef DOCKER_REGISTRY_ENV_H
#define DOCKER_REGISTRY_ENV_H

#define LAYER_FTYPE_TAR "TAR"
#define LAYER_FTYPE_TAR_GZ "TAR_GZ"

#define DOCKER_AUTH_URL "https://auth.docker.io/token"
#define DOCKER_HUB_URL "https://registry.hub.docker.com/v2/library/"
#define DEFAULT_SERVICE "registry.docker.io"


char* get_auth_url_for(char* service, char* image_name);

char* get_auth_url_post_fields(char* service, char* image_name);

char* get_manifest_url_for(char* image_name, char* image_version);

char* get_manifest_url_post_fields(char* image_name, char* token);

char* get_manifest_layer_url_for(char* image, char* sha);

#endif // DOCKER_REGISTRY_ENV_H