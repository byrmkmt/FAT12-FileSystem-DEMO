all: project

project: makeFileSystem.o
	gcc -o makeFileSystem makeFileSystem.o -lm

makeFileSystem.o: makeFileSystem.c
	gcc -c makeFileSystem.c

clean:
	rm *.o makeFileSystem