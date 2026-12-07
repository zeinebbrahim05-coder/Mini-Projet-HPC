CC      = gcc
CFLAGS  = -O2 -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=199309L -Iinclude
LDFLAGS =

# --- Simulation séquentielle (Membre 1) ---
SRC_SEQ = src/grille.c src/robot.c src/simulation_seq.c
BIN_SEQ = main_seq

# --- RLE séquentiel (Membre 3) ---
SRC_RLE = src/rle.c src/main_rle_seq.c
BIN_RLE = main_rle_seq

all:  rle

seq: $(BIN_SEQ)

$(BIN_SEQ): $(SRC_SEQ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

rle: $(BIN_RLE)

$(BIN_RLE): $(SRC_RLE)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
clean:
	rm -f $(BIN_SEQ) $(BIN_RLE) *.o

.PHONY: all seq rle clean
