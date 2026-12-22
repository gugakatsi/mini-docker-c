
# Mini Docker — C

An experimental container runtime written in C, exploring the Linux kernel primitives and image distribution mechanisms underlying Docker.

The project implements selected parts of container creation, image retrieval, filesystem isolation, and process execution without using the Docker API for the core runtime logic.

## Features

- Docker Registry API integration
- Bearer token authentication
- Image manifest retrieval and parsing
- Image layer downloading using libcurl
- TAR and GZIP archive extraction
- Root filesystem isolation using `chroot`
- PID namespace creation using `unshare`
- Process creation and execution using `fork` and `execv`
- Child process exit status propagation
- Memory-mapped file operations using `mmap`

## Architecture

```text
CLI
 │
 ├── Docker Registry
 │   ├── Authentication
 │   ├── Manifest retrieval
 │   └── Layer downloading
 │
 ├── Filesystem Preparation
 │   ├── Archive extraction
 │   ├── Required file copying
 │   └── Filesystem mounts
 │
 ├── Process Isolation
 │   ├── chroot
 │   └── PID namespace
 │
 └── Process Execution
     ├── fork
     ├── execv
     └── waitpid
```

## Project Structure

```text
app/
├── main.c                 # Runtime and process management
├── docker-registry.c      # Registry API operations
├── docker-registry-env.c  # Registry endpoint construction
├── http.c                 # HTTP requests and file downloads
├── archive-utils.c        # Archive extraction
├── parsing-utils.c        # Token and manifest parsing
└── file-utils.c
```

## Container Lifecycle

1. Request an authentication token from Docker Hub.
2. Retrieve the image manifest.
3. Parse layer digests and media types.
4. Download and extract the supported image layer.
5. Prepare the root filesystem.
6. Change the process root directory using `chroot`.
7. Create a PID namespace.
8. Execute the requested command in a child process.
9. Wait for the child process and propagate its exit status.

## Technical Concepts

This project explores:

- Linux namespaces
- Process lifecycle management
- Filesystem isolation
- Linux system calls
- Virtual memory and memory-mapped I/O
- Container image distribution
- Content-addressed image layers
- HTTP communication in C
- Manual memory management

## Getting Started

The implementation relies on Linux-specific system calls. A Dockerfile is provided to create a Linux development environment.

### Requirements

- Docker
- GCC
- libcurl
- Linux kernel support for PID namespaces

### Build

```sh
docker build -t mini-docker-c .
```

### Command Syntax

```sh
./your_docker.sh run <image> <command> [arguments...]
```

The runtime currently targets public Docker Hub library images using the `latest` tag and requires elevated privileges for namespace and filesystem operations.

Experiment only inside a disposable Linux environment using trusted images.

## Project Status

This is an educational implementation, not a production-ready container runtime or a secure isolation boundary.

Current limitations include:

- Single-layer image downloading and extraction
- Limited image manifest and JSON parsing
- No cgroups or resource limits
- No network namespace isolation
- No complete OCI image support
- Incomplete filesystem layer semantics
- Limited resource cleanup and error handling

## Acknowledgments

Originally developed as part of the [Build Your Own Docker](https://codecrafters.io/challenges/docker) challenge by CodeCrafters.
