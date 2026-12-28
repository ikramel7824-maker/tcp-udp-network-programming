CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c99 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE

TARGETS = client_tcp serveur_tcp client_udp serveur_udp

.PHONY: all clean

all: $(TARGETS)

%: src/%.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(TARGETS)
