CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11
TARGET  = combate_demo

OBJS = main_demo.o combatente.o inimigo.o combate.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

main_demo.o: main_demo.c combatente.h inimigo.h combate.h
	$(CC) $(CFLAGS) -c main_demo.c

combatente.o: combatente.c combatente.h
	$(CC) $(CFLAGS) -c combatente.c

inimigo.o: inimigo.c inimigo.h combatente.h
	$(CC) $(CFLAGS) -c inimigo.c

combate.o: combate.c combate.h combatente.h
	$(CC) $(CFLAGS) -c combate.c

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe

.PHONY: all run clean
