#ifndef DOCKER_REGISTRY_H
#define DOCKER_REGISTRY_H

// Authorizes the user and retrieves a token for accessing the image registry.
// @param image: The name of the image.
// @param permissions: A list of permissions required for the authorization.
// @return: A token string if successful, otherwise NULL.
char* authorize(char* image, char **permissions);

// Fetches the manifest for a specified image version.
// @param image: The name of the image.
// @param image_version: The version/tag of the image.
// @param token: The authorization token.
// @param layer_list: An output parameter for the list of layer URLs.
// @param layer_ftype_list: An output parameter for the list of layer file types.
// @return: 0 on success, non-zero on failure.
int fetch_image_manifest(char* image, 
    char *image_version, 
    char *token,
    char **layer_list, 
    char **layer_ftype_list
);

// Downloads image layers to the specified directory.
// @param layers: A list of layer URLs.
// @param layer_types: A list of layer file types.
// @param dir: The directory where layers will be downloaded.
// @param token: The authorization token.
// @return: 0 on success, non-zero on failure.
int download_image_layers(char *image, char **layers, char **layer_types, char *dir, char *token);

// Extracts image layers to the specified directory.
// @param layers: A list of layer file paths.
// @param layer_types: A list of layer file types.
// @param dir: The directory where layers will be extracted.
// @return: 0 on success, non-zero on failure.
int extract_image_layers(char **layers, char **layer_types, char *dir);

#endif // DOCKER_REGISTRY_H