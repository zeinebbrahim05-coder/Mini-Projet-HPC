CC      = gcc
CFLAGS  = -O2 -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=199309L -Iinclude

COMMUN  = src/grille.c src/robot.c src/validation.c

.PHONY: seq openmp test clean

seq: main_seq

main_seq: src/simulation_seq.c $(COMMUN)
	$(CC) $(CFLAGS) -o $@ $^
openmp: main_openmp

main_openmp: src/simulation_openmp.c $(COMMUN)
	$(CC) $(CFLAGS) -fopenmp -o $@ $^
test: tests/test_validation.c src/robot.c src/validation.c
	$(CC) $(CFLAGS) -o test_validation $^
	./test_validation

# Les cibles openmp et mpi sont ajoutees par les autres membres.

clean:
	rm -f main_seq main_openmp test_validation
