all: project

project: fileSystemOper.o
	gcc -o fileSystemOper fileSystemOper.o -lm

fileSystemOper.o: fileSystemOper.c
	gcc -c fileSystemOper.c

clean:
	rm *.o fileSystemOper