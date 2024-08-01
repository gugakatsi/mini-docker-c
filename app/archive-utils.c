#include "archive-utils.h"
#include "docker-registry-env.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

// Function to ensure a directory exists
void ensure_directory_exists(const char *dir) {
    // struct stat st;
    // if (stat(dir, &st) != 0) {
    //     if (mkdir(dir, 0755) != 0) {
    //         perror("Error creating directory");
    //         exit(EXIT_FAILURE);
    //     }
    // } else if (!S_ISDIR(st.st_mode)) {
    //     fprintf(stderr, "%s is not a directory\n", dir);
    //     exit(EXIT_FAILURE);
    // }
}

int untar_uncompress_into(const char *tar_filename, const char *tar_type, const char *dir) {
    // Ensure the directory exists
    ensure_directory_exists(dir);

    // Allocate memory for the command string
    size_t cmd_len = strlen(tar_type) + strlen(tar_filename) + strlen(dir) + 50;
    char *cmd = (char *)malloc(cmd_len);
    if (cmd == NULL) {
        perror("Error allocating memory for command");
        return -1;
    }

    // Construct the command string
    snprintf(cmd, cmd_len, "%s %s -C %s", tar_type, tar_filename, dir);

    // Print the constructed command
    // printf("Executing command: %s\n", cmd);

    // Execute the command
    int result = system(cmd);
    if (result == -1) {
        perror("system failed");
        free(cmd);
        return -1;
    }

    // Check the command execution result
    if (WIFEXITED(result) && WEXITSTATUS(result) == 0) {
        // printf("Untarred successfully %s into %s\n", tar_filename, dir);
    } else {
        fprintf(stderr, "Command failed with status %d\n", WEXITSTATUS(result));
        free(cmd);
        return -1;
    }

    // Free the allocated memory
    free(cmd);
    return 0;
}

char* get_tar_sys_command_for(char* tar_type) {
    if (strcmp(tar_type, LAYER_FTYPE_TAR) == 0) {
        return UNARCHIVE_TAR;
    } else if (strcmp(tar_type, LAYER_FTYPE_TAR_GZ) == 0) {
        return UNARCHIVE_TAR_GZIP;
    }
    return NULL;
}