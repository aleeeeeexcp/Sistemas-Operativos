shell: p1.o list.o 
	gcc -o shell p1.o list.o -g -Wall
	
list.o: list.c list.h
	gcc -c list.c -g -Wall

p1.o: p1.c list.h
	gcc -c p1.c -g -Wall
	
clean:
	rm -f list.o p1.o shell	 
