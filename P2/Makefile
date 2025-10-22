shell: p2.o list.o listMem.o
	gcc -o shell p2.o list.o listMem.o -g -Wall
	
list.o: list.c list.h
	gcc -c list.c -g -Wall

listMem.o: listMem.c listMem.h
	gcc -c listMem.c -g -Wall

p2.o: p2.c list.h
	gcc -c p2.c -g -Wall
	
clean:
	rm -f listMem.o list.o p2.o shell	 
