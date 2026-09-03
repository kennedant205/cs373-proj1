CFLAGS=-Wall -g

kennedy_p1: kennedy_p1.o
	gcc -o $@ kennedy_p1.o $(CFLAGS)

main.o: kennedy_p1.c node.h
	gcc -c kennedy_p1.c $(CFLAGS)

test: kennedy_p1
	./kennedy_p1 sample_1.txt 101010101010101010101010101010101010111101

gdb: kennedy_p1
	gdb --args ./kennedy_p1 sample_1.txt 101010101010101010101010101010101010111101

valgrind: kennedy_p1
	valgrind --leak-check=full ./kennedy_p1 sample_1.txt 101010101010101010101010101010101010111101

clean:
	rm -rf kennedy_p1 *.o
