CC      = gcc
CFLAGS  = -Wall -Wextra -O2

LIB      = libmonitor.a
LIB_OBJ  = monitor.o
SERVER   = server
CLIENT   = client

all: $(LIB) $(SERVER) $(CLIENT)

$(LIB_OBJ): monitor.c monitor.h
	$(CC) $(CFLAGS) -c monitor.c -o monitor.o

$(LIB): $(LIB_OBJ)
	ar rcs $(LIB) $(LIB_OBJ)

$(SERVER): server.c $(LIB)
	$(CC) $(CFLAGS) -o $(SERVER) server.c $(LIB)

$(CLIENT): client.c
	$(CC) $(CFLAGS) -o $(CLIENT) client.c

clean:
	rm -f *.o $(LIB) $(SERVER) $(CLIENT)

.PHONY: all clean
