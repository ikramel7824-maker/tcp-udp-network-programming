# TCP/UDP Network Programming in C

![Language](https://img.shields.io/badge/Language-C-blue)
![Platform](https://img.shields.io/badge/Platform-Linux-orange)
![Protocols](https://img.shields.io/badge/Protocols-TCP%20%7C%20UDP-green)
![Grade](https://img.shields.io/badge/Academic%20Grade-20%2F20-brightgreen)

## Overview

Academic networking project developed at Université Paris-Saclay
as part of a double degree in Mathematics and Computer Science.

This project implements TCP and UDP client-server communication
using POSIX sockets in C.

**Academic grade: 20/20.**

## Features

- TCP connection-oriented communication
- UDP connectionless communication
- IPv4 socket programming
- Client IP address and port identification
- UDP application-level acknowledgements (ACK)
- TCP message exchange and typing-time measurement
- Socket error handling
- Network byte order conversion
- Automated compilation using GNU Make

## Technical Skills

- C programming
- Linux and POSIX system calls
- TCP/IP networking
- Socket programming
- Client-server architecture
- Application-layer protocols
- GCC and GNU Make

## Project Structure

    src/
    ├── client_tcp.c
    ├── serveur_tcp.c
    ├── client_udp.c
    └── serveur_udp.c
    Makefile
    README.md

## Build

Requirements: Linux, GCC and GNU Make.

```bash
make
```

## Usage

### TCP

Start the server:

```bash
./serveur_tcp
```

In another terminal:

```bash
./client_tcp localhost
```

### UDP

Start the server:

```bash
./serveur_udp
```

In another terminal:

```bash
./client_udp localhost
```

Both servers use port 9600.

## Security Considerations

This project is intended for educational use in a controlled
network environment.

Communication is not encrypted or authenticated.
Production deployment would require additional security
mechanisms, input validation and resource management.

## Academic Context

Université Paris-Saclay
Double Degree in Mathematics and Computer Science

## Author

Ikram El Kaddari

[LinkedIn](https://www.linkedin.com/in/ikram-el-kaddari-802b9a2a4/)
