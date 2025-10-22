shell: p3.o list.o listMem.o listProc.o
	gcc -o shell p3.o list.o listMem.o listProc.o -g -Wall
	
list.o: list.c list.h
	gcc -c list.c -g -Wall

listMem.o: listMem.c listMem.h
	gcc -c listMem.c -g -Wall

listProc.o: listProc.c listProc.h
	gcc -c listProc.c -g -Wall

p3.o: p3.c list.h
	gcc -c p3.c -g -Wall
	
clean:
	rm -f listProc.o listMem.o list.o p3.o shell	 
