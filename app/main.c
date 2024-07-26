#define _GNU_SOURCE

#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <errno.h>
#include <sched.h>

#include "http.h"
#include "docker-registry-env.h"
#include "archive-utils.h"
#include "parsing-utils.h"

// Usage: your_docker.sh run <image> <command> <arg1> <arg2> ...
// Function to parse the library name from otool output
char* parse_library_name(char full_output[]) {
    char *pathname = (char *) malloc((strlen(full_output) + 1) * sizeof(char));
    if (pathname == NULL) {
        perror("Error allocating memory for pathname");
        exit(errno); // Specific exit code for memory allocation failure
    }

    int path_i = 0;
    for (int i = 0; i < strlen(full_output); i++) {
        if (isspace(full_output[i])) {
            continue; // Skip leading spaces
        }

        // Read until a space or '(' character is encountered
        while (full_output[i] != ' ' && full_output[i] != '(' && full_output[i] != '\0') {
            pathname[path_i++] = full_output[i++];
        }
        pathname[path_i] = '\0';
        break;
    }

    return pathname;
}

// Function to list shared libraries of a binary using otool
char** list_shared_libraries(const char *filename) {
    char command[256];
    snprintf(command, sizeof(command), "ldd %s", filename);
    
    FILE *fp = popen(command, "r");
    if (fp == NULL) {
        perror("popen");
        exit(errno); // Specific exit code for popen failure
    }

    char buffer[1024];
    int dep_i = 0;
    size_t deps_size = 10; // Initial allocation for 10 dependencies
    char **deps = (char **) malloc(deps_size * sizeof(char *));

    if (deps == NULL) {
        perror("Error allocating memory for deps");
        pclose(fp);
        exit(errno); // Specific exit code for memory allocation failure
    }

    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        // printf("> %s", buffer);

        // Remove newline character if present
        buffer[strcspn(buffer, "\n")] = '\0';

        // Parse library name from buffer
        char *pathname = parse_library_name(buffer);
        if (pathname == NULL) {
            perror("Error parsing library name");
            continue;
        }

        // Reallocate memory if needed
        if (dep_i >= deps_size) {
            deps_size *= 2;
            deps = (char **) realloc(deps, deps_size * sizeof(char *));
            if (deps == NULL) {
                perror("Error reallocating memory for deps");
                free(pathname);
                pclose(fp);
                exit(errno); // Specific exit code for memory allocation failure
            }
        }

        // Allocate memory for the new dependency string
        deps[dep_i] = pathname;
        dep_i++;
    }

    // Close the pipe
    pclose(fp);

    // Null-terminate the dependencies array
    deps = realloc(deps, (dep_i + 1) * sizeof(char *));
    deps[dep_i] = NULL;

    return deps;
}

int make_temp_chroot_dir(const char *dir_name) {
    mode_t mode = 0755;  // rwxr-xr-x

    if (mkdir(dir_name, mode) == 0) {
        return 0;  // Directory created successfully
    }

    // Check if the error is due to directory already existing
    if (errno == EEXIST) {
        // printf("Directory '%s' already exists. Ignoring...\n", dir_name);
        // exit(errno);  // Treat as success (since we're ignoring this error)
        return 0;
    }

    // Other errors
    perror("Error creating temporary directory");
    exit(errno); // Specific exit code for mkdir failure
}

void create_directories(const char *path) {
    char temp_path[256];
    char *p = NULL;
    size_t len;

    snprintf(temp_path, sizeof(temp_path), "%s", path);
    len = strlen(temp_path);

    // Remove the filename component
    for(p = temp_path + len - 1; p != temp_path; p--) {
        if(*p == '/') {
            *p = '\0';
            break;
        }
    }

    // Iterate over the path and create directories as needed
    for(p = temp_path + 1; *p; p++) {
        if(*p == '/') {
            *p = '\0';
            mkdir(temp_path, S_IRWXU);
            *p = '/';
        }
    }
    mkdir(temp_path, S_IRWXU);
}

int file_exists(const char *filename) {
    return access(filename, F_OK) == 0;
}

void clone_file_into(const char *filename, const char *new_filename) {
    // printf("cloning %s into %s", filename, new_filename);
    if (!file_exists(filename)) {
        // printf("Errno %i", errno);
		printf("No such file or directory");
        exit(errno); // Specific exit code for file not found
    }

    struct stat file_stats;
    
    int fd_from = open(filename, O_RDONLY);
    if (fd_from == -1) {
        perror("Error opening source file");
        exit(errno); // Specific exit code for file open failure
    }
    
    if (fstat(fd_from, &file_stats) == -1) {
        perror("Error getting file stats");
        close(fd_from);
        exit(errno); // Specific exit code for fstat failure
    }

    void *address = mmap(0, file_stats.st_size, PROT_READ, MAP_PRIVATE, fd_from, 0);
    if (address == MAP_FAILED) {
        perror("Error mapping source file");
        close(fd_from);
        exit(errno); // Specific exit code for mmap failure
    }

    // Ensure the directory exists before creating the file
    create_directories(new_filename);

    int fd_to = open(new_filename, O_CREAT | O_WRONLY | O_TRUNC, 0777);
    // FIXME
    if (fd_to == -1) {
        // printf("For old %s -> %s", filename, new_filename);
        perror("Error creating destination file");
        munmap(address, file_stats.st_size);
        close(fd_from);
        exit(errno); // Specific exit code for file creation failure
    }

    if (write(fd_to, address, file_stats.st_size) == -1) {
        printf("For old %s -> %s", filename, new_filename);
        perror("Error writing to destination file");
        exit(errno); // Specific exit code for file write failure
    }

    munmap(address, file_stats.st_size);
    close(fd_from);
    close(fd_to);
}

char* get_new_filename(const char *filename, const char *dir) {
    // printf("%s%s", dir, filename);
    size_t new_name_len = strlen(dir) + strlen(filename) + 1; // +2 for '/' and '\0'
    char *new_name = (char *) malloc(new_name_len);
    if (new_name == NULL) {
        perror("Error allocating memory for new filename");
        exit(errno); // Specific exit code for memory allocation failure
    }
    snprintf(new_name, new_name_len, "%s%s", dir, filename);
    return new_name;
}

void copy_required_files(const char *command, char **deps_array, const char *destination) {
    // Clone command manually
    char *new_command_f_name = get_new_filename(command, destination);
    if (new_command_f_name != NULL) {
        // printf("commando %s", command);
        clone_file_into(command, new_command_f_name);
        free(new_command_f_name);
        // free(command);
    }

    // if (deps_array != NULL) {}
    // for (int i = 1; deps_array[i] != NULL; i++) {
    //     // printf("File %s", deps_array[i]);
    //     char *filename = deps_array[i];
    //     char *new_filename = get_new_filename(filename, destination);
    //     if (new_filename != NULL) {
    //         clone_file_into(filename, new_filename);
    //         free(new_filename);
    //         // free(filename);
    //     }
    // }
}

// Placeholder for chroot functionality
int chroot_into(const char *destination) {
    // Placeholder: Implement chroot functionality
    if (chroot(destination) == -1) {
        perror("chroot");
        exit(errno); // Specific exit code for chroot failure
    } 
    return 0;
}

char* get_full_command_name(char *command) {
    const char *dir = "/bin/";
    size_t full_name_len = strlen(command) + strlen(dir) + 1; // +1 for '\0'
    char *full_name = (char *) malloc(full_name_len);
    if (full_name == NULL) {
        perror("Error allocating memory for new filename");
        exit(EXIT_FAILURE); // Use EXIT_FAILURE for general failure
    }
    snprintf(full_name, full_name_len, "%s%s", dir, command);
    return full_name;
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

char* fetch_http_response(const char *url, const char *token) {
    CURL *curl_handle;
    CURLcode res;
    struct MemoryStruct chunk;
    struct curl_slist *headers = NULL;
    char auth_header[4096];

    chunk.memory = malloc(1);  // initial allocation
    chunk.size = 0;

    if (!chunk.memory) {
        printf("not enough memory (initial malloc failed)\n");
        return NULL;
    }

    curl_global_init(CURL_GLOBAL_ALL);
    curl_handle = curl_easy_init();

    if(curl_handle) {
        if (token) {
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", token);
            headers = curl_slist_append(headers, auth_header);
            printf("Using Authorization Header: %s\n", auth_header);
        }
        
        curl_easy_setopt(curl_handle, CURLOPT_URL, url);
        curl_easy_setopt(curl_handle, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, (void *)&chunk);

        res = curl_easy_perform(curl_handle);

        if(res != CURLE_OK) {
            fprintf(stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
            free(chunk.memory);
            chunk.memory = NULL;
        }

        curl_easy_cleanup(curl_handle);
        curl_slist_free_all(headers);
    }

    curl_global_cleanup();

    return chunk.memory;
}

int main(int argc, char *argv[]) {
	// Disable output buffering
	setbuf(stdout, NULL);

	// command and child pid proc 
	char *command = argv[3];

    // printf("ARGV docker=exp %s", argv[3]);
    // Fetch auth token first
    CURL *curl;
    init_curl_globally();
    char* auth_url = get_auth_url_for(DEFAULT_SERVICE, "alpine");
    char* auth_post_fields = NULL;
    char* auth_res = fetch_http_response(auth_url, NULL);

    if (auth_res == NULL) {
        exit(errno);
        
    }

    // Parse token and Fetch image manifest
    char* auth_token = parse_token_from_http_response(auth_res);
    char* manifest_url = get_manifest_url_for("alpine");
    char* image_manifest_res = post_req_to_url(curl, manifest_url, NULL, auth_token);

    printf("\nToken auth %s\n", auth_token);
    printf("\nAut hres %s\n", auth_res);


    if (image_manifest_res == NULL) {
        exit(errno);
    }
    printf("Image manifest %s", image_manifest_res);

    cleanup_curl_globally();

	// Chroot
    char *full_command_name = get_full_command_name(argv[4]);
	// char **deps_array = list_shared_libraries(full_command_name);
    // printf("Error? %s | and deps %s|", argv[4], deps_array[0]);
    // if (true) {
        // display_deps_array(deps_array);
    char *temp_dir = "./temp132";
    if (make_temp_chroot_dir(temp_dir) == 0) {  
        // printf("copie-ed %s", deps_array[0]);
        // copy_required_files(full_command_name, deps_array, temp_dir); // FIXME: ignore file exists error -> check if file has any content?
        copy_required_files(argv[3], NULL, temp_dir);

        if (chroot_into(temp_dir) == 0) {
            // Change directory inside chroot
            // printf("chrooted-ed\n");

            if (chdir("/") == -1) {
                perror("chdir");
                exit(errno); // Specific exit code for chdir failure
            }
        }
    }

    // for (int i = 0; deps_array[i] != NULL; i++) free(deps_array[i]);
    // free(deps_array);
    // }

    // chdir("/");
    // printf("chdir-ed");

    // change namespace
    if (unshare(CLONE_NEWPID) == -1) {
        exit(errno);
    }

	// Child proc
	int child_pid = fork();
	
	// pipe
	int pc_pipe[2];
	if (pipe(pc_pipe)) {
		fprintf(stderr, "Pipe failed\n");
		exit(errno); // Specific exit code for pipe failure
	}
	
	if (child_pid == -1) {
	    printf("Error forking!");
	    exit(errno); // Specific exit code for fork failure
	}
	
	if (child_pid == 0) {
		// Child proc
		close(pc_pipe[0]);
		dup2(STDOUT_FILENO, pc_pipe[1]);
		dup2(STDERR_FILENO, pc_pipe[1]);

		// execv(command, &argv[3]);
		// Execute command inside chroot
        // printf("arg 1 %s arg 2 %s", argv[4], argv[5]);
		if (execv(command, &argv[3]) == -1) {
			// perror("execv");
            char buf[256];
            // printf("error from %s", argv[4]);
            strerror_r(errno, buf, sizeof(buf));
            fprintf(stdout, buf);
			exit(errno); // Specific exit code for execv failure
		}
	} else {
		// Parent proc
		dup2(pc_pipe[0], STDOUT_FILENO);
		close(pc_pipe[1]);

		int status_ptr;
		waitpid(child_pid, &status_ptr, 0);
		printf("Child terminated");

       if (WIFEXITED(status_ptr)) {
            printf("Child terminated with exit status %d\n", WEXITSTATUS(status_ptr));
            return WEXITSTATUS(status_ptr);
        } else {
            printf("Child terminated abnormally\n");
            exit(errno); // Specific exit code for abnormal termination
        }	
	}

	return 0;
}
