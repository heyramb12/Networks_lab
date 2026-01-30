CC = gcc
CFLAGS = -Wall
LIBS = -L. -lktpsocket

all: libktpsocket.a initktpsocket user1 user2

run_initktpsocket: initktpsocket
	./initktpsocket

run_user1: user1
	./user1

run_user2: user2
	./user2

initktpsocket: initktpsocket.c libktpsocket.a
	$(CC) $(CFLAGS) -o $@ initktpsocket.c $(LIBS)

user1: user1.c libktpsocket.a
	$(CC) $(CFLAGS) -o $@ user1.c $(LIBS)

user2: user2.c libktpsocket.a
	$(CC) $(CFLAGS) -o $@ user2.c $(LIBS)

libktpsocket.a: ktpsocket.o
	ar rcs $@ ktpsocket.o

ktpsocket.o: ktpsocket.c ktpsocket.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o *.a initktpsocket user1 user2
	rm -f *.*.*.*_*.txt
