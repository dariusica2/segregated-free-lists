# Copyright Ionita Alexandru-Darius 312CAa 2023-2024

CC=gcc
CFLAGS=-Wall -Wextra -std=c99

# define targets
TARGETS = sfl

build: $(TARGETS)

sfl: Segregated_Free_Lists.c
	$(CC) $(CFLAGS) Segregated_Free_Lists.c -o sfl
	
run_sfl:
	./sfl

pack:
	zip -FSr 312CA_IonitaAlexandruDarius_Tema1.zip README Makefile *.c *.h

clean:
	rm -f $(TARGETS)

.PHONY: pack clean
