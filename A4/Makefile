user1:
	gcc -o u1 user1.c init.c ksocket.c
	./u1 127.0.0.1 5000 127.0.0.1 20000

user2:
	gcc -o u2 user2.c init.c ksocket.c
	./u2 127.0.0.1 20000 127.0.0.1 5000

clean:
	rm u2 u1 *_output.txt
