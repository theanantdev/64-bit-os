# 64-bit OS

A small 64-bit operating system kernel targeting x86_64. The project uses a
Docker-based cross-compilation environment and can be booted with QEMU.

## Requirements

- Docker
- QEMU (`qemu-system-x86_64`)

## Build

Build the development environment image from the repository root:

```sh
docker build -t 64-bit-os -f buildenv/Dockerfile .
```

Start a container with the repository mounted:

```sh
docker run --rm -it -v "$(pwd)":/root/env 64-bit-os
```

Inside the container, build the x86_64 kernel and bootable ISO:

```sh
make build-x86_64
```

The generated ISO is written to `dist/x86_64/kernels.iso`.

## Run

From the repository root, boot the generated ISO with QEMU:

```sh
qemu-system-x86_64 -cdrom dist/x86_64/kernels.iso
```