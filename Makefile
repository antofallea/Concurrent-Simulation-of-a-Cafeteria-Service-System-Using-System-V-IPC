CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c99 -D_GNU_SOURCE
SRC_DIR = src
BIN_DIR = bin
INC_DIR = include

# Assicurati che tutti i target siano corretti
all: $(BIN_DIR) $(BIN_DIR)/responsabile $(BIN_DIR)/operatore_primi $(BIN_DIR)/operatore_secondi \
     $(BIN_DIR)/operatore_coffee $(BIN_DIR)/operatore_cassa $(BIN_DIR)/utente

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/responsabile: $(SRC_DIR)/responsabile.c $(SRC_DIR)/config.c $(SRC_DIR)/shared_memory.c \
                        $(SRC_DIR)/semafori.c $(SRC_DIR)/message_queue.c $(SRC_DIR)/stazioni.c $(SRC_DIR)/utils.c
	$(CC) $(CFLAGS) -o $@ $^ -I$(INC_DIR)

$(BIN_DIR)/operatore_primi: $(SRC_DIR)/operatore_primi.c $(SRC_DIR)/config.c $(SRC_DIR)/shared_memory.c \
                           $(SRC_DIR)/semafori.c $(SRC_DIR)/message_queue.c $(SRC_DIR)/utils.c
	$(CC) $(CFLAGS) -o $@ $^ -I$(INC_DIR)

$(BIN_DIR)/operatore_secondi: $(SRC_DIR)/operatore_secondi.c $(SRC_DIR)/config.c $(SRC_DIR)/shared_memory.c \
                             $(SRC_DIR)/semafori.c $(SRC_DIR)/message_queue.c $(SRC_DIR)/utils.c
	$(CC) $(CFLAGS) -o $@ $^ -I$(INC_DIR)

$(BIN_DIR)/operatore_coffee: $(SRC_DIR)/operatore_coffee.c $(SRC_DIR)/config.c $(SRC_DIR)/shared_memory.c \
                            $(SRC_DIR)/semafori.c $(SRC_DIR)/message_queue.c $(SRC_DIR)/utils.c
	$(CC) $(CFLAGS) -o $@ $^ -I$(INC_DIR)

$(BIN_DIR)/operatore_cassa: $(SRC_DIR)/operatore_cassa.c $(SRC_DIR)/config.c $(SRC_DIR)/shared_memory.c \
                           $(SRC_DIR)/semafori.c $(SRC_DIR)/message_queue.c $(SRC_DIR)/utils.c
	$(CC) $(CFLAGS) -o $@ $^ -I$(INC_DIR)

$(BIN_DIR)/utente: $(SRC_DIR)/utente.c $(SRC_DIR)/config.c $(SRC_DIR)/shared_memory.c \
                  $(SRC_DIR)/semafori.c $(SRC_DIR)/message_queue.c $(SRC_DIR)/stazioni.c $(SRC_DIR)/utils.c
	$(CC) $(CFLAGS) -o $@ $^ -I$(INC_DIR)

clean:
	rm -rf $(BIN_DIR)
	rm -f *.o

# Aggiungi target per verificare che tutti gli eseguibili esistano
check: all
	@echo "=== VERIFICA ESEGUIBILI ==="
	@test -f $(BIN_DIR)/responsabile && echo "✅ responsabile OK" || echo "❌ responsabile MISSING"
	@test -f $(BIN_DIR)/operatore_primi && echo "✅ operatore_primi OK" || echo "❌ operatore_primi MISSING"
	@test -f $(BIN_DIR)/operatore_secondi && echo "✅ operatore_secondi OK" || echo "❌ operatore_secondi MISSING"
	@test -f $(BIN_DIR)/operatore_coffee && echo "✅ operatore_coffee OK" || echo "❌ operatore_coffee MISSING"
	@test -f $(BIN_DIR)/operatore_cassa && echo "✅ operatore_cassa OK" || echo "❌ operatore_cassa MISSING"
	@test -f $(BIN_DIR)/utente && echo "✅ utente OK" || echo "❌ utente MISSING"

.PHONY: all clean check