#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdlib.h>
#include <signal.h>


// Usage: your_docker.sh run <image> <command> <arg1> <arg2> ...
int main(int argc, char *argv[]) {
	// Disable output buffering
	setbuf(stdout, NULL);

	// command and child pid proc 
	char *command = argv[3];
	int child_pid = fork();
	
	// pipe
	int pc_pipe[2];
	if (pipe(pc_pipe)) {
		fprintf(stderr, "Pipe failed\n");
		return EXIT_FAILURE;
	}
	
	if (child_pid == -1) {
	    printf("Error forking!");
	    return 1;
	}
	
	if (child_pid == 0) {
		// Child proc
		close(pc_pipe[0]);
		dup2(STDOUT_FILENO, pc_pipe[1]);
		dup2(STDERR_FILENO, pc_pipe[1]);

		execv(command, &argv[3]);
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
            return EXIT_FAILURE;
        }	
	}

	return 0;
}
