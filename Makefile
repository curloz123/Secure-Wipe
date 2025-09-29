CC=gcc
CFLAGS=-Wall
SRC=src
INCLUDE=include
TARGET=prog
OBJ=nist.o ata.o detectDevice.o main.o

all: $(TARGET)


prog: $(OBJ)
	@$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)
	@echo ""
	@chmod +x $(TARGET)

%.o: $(SRC)/%.c
	$(CC) -I$(INCLUDE) $(CFLAGS) -c $< -o $@

clean:
	@rm ./*.o $(TARGET)

