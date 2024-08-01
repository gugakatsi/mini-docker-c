#include "archive-utils.h"
#include "docker-registry-env.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

int untar_uncompress_into(char *tar_filename, const char *tar_type) {
    // Make a copy of tar_type because strtok modifies the string
    char *sys_command = strdup(tar_type);
    if (sys_command == NULL) {
        perror("strdup failed");
        return -1;
    }

    FILE *file = fopen(tar_filename, "rb");
    if (file == NULL) {
        perror("Error opening file");
        // continue;
    }

    // Split the sys_command into the command and its options
    char *command = strtok(sys_command, " ");
    char *options[10];
    int i = 0;

    while (command != NULL) {
        options[i++] = command;
        command = strtok(NULL, " ");
    }

    // Append tar_filename to options
    options[i++] = tar_filename;
    options[i] = NULL; // Null-terminate the array

    // Fork a new process to execute the command
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork failed");
        free(sys_command);
        return -1;
    } else if (pid == 0) {
        // Child process: execute the command
        if (execvp(options[0], options) == -1) {
            printf("opt %s opts %s\n", options[0], options);
            perror("execvp failed");
            exit(errno);
        }
    } else {
        // Parent process: wait for the child to finish
        int status;
        waitpid(pid, &status, 0);
        if (status != 0) {
            fprintf(stderr, "Command failed with status %d\n", status);
            free(sys_command);
            return -1;
        }
    }

    printf("Untarred successfully %s\n", tar_filename);

    free(sys_command);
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