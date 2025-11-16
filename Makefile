CC = gcc
CFLAGS = -Wall -Wextra -pthread -g
TARGET = chash
OBJS = chash.o hash.o rwlock.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

chash.o: chash.c hash.h rwlock.h
	$(CC) $(CFLAGS) -c chash.c

hash.o: hash.c hash.h
	$(CC) $(CFLAGS) -c hash.c

rwlock.o: rwlock.c rwlock.h
	$(CC) $(CFLAGS) -c rwlock.c

clean:
	rm -f $(TARGET) $(OBJS) hash.log

.PHONY: all clean