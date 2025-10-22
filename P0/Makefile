shell: p0.o list.o
	gcc -o shell p0.o list.o -g
	
list.o: list.c list.h
	gcc -c list.c -g
	
p0.o: p0.c list.h
	gcc -c p0.c -g
	
clean:
	rm -f list.o p0.o shell	 
