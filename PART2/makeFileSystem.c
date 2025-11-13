#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define KB 1024
#define BLOCK_COUNT 4096

/* Input checking... */
void inputChecking(char block_value[],char filename[]);
void createFAT();
void createEmptyFileSystem();

/*	Filename is a file which stored a file system inside.	*/
char* file_system;
/* 	File system block size */
double block_size;
/*	Maximum partition size */
int max_partition_size;

int 
main(int argc, char* argv[]){
	if(argc!=3){
		printf("Please enter the three arguments! Try again.\n");
		exit(1);
	}
	inputChecking(argv[1],argv[2]);
	createEmptyFileSystem();
	createFAT();
	return 0;
}

void 
createFAT(){
	FILE *fptr;
	int i;
	if((fptr = fopen("fat12table.txt","w"))==NULL){
		printf("File can't be created.\n");
		exit(1);
	}
	fprintf(fptr,"%s","XX-1\n");
	for(i=0;i<BLOCK_COUNT-1;++i){
		fprintf(fptr,"%s","XXXX\n");
	}
	fclose(fptr);
}

void 
createEmptyFileSystem(){
	FILE *fptr;
	int i,j;
	int real;
  	char modified_time[10];
  	char modified_date[10];
	if((fptr = fopen(file_system,"w"))==NULL){
		printf("File can't be created.\n");
		exit(1);
	}

	/*-------------Super block is defined-------------*/

	/*	File system type	*/
	fprintf(fptr,"%s ","FAT12");
	//	Block size
	real = block_size * KB;
	if(real == 512)
		fprintf(fptr,"%s"," ");
	fprintf(fptr,"%d ",real);
	// Root directory
	fprintf(fptr,"%s ",".");


	// In the starting, all blocks are free. Representing with *.
	for(i = 0; i < BLOCK_COUNT; ++i){
		// We eliminated 13 bayts in last block because of a size of super block.
		if(i== BLOCK_COUNT - 1)
			real = real - 13;
		for(j=0; j < real - 1; ++j)
			fprintf(fptr,"%c",'*');
		fprintf(fptr,"%c",'\n');
	}

	printf("%d mgb disk partition size is allocated.\n",max_partition_size);
	fclose(fptr);
}

void 
inputChecking(char block_value[],char filename[]){
	if(sscanf(block_value, "%lf", &block_size) != 1){
		printf("Block size should be positive floating point number.\n");
		exit(1);
	}
	int check = (1000 * block_size);
	if(check != 500 && check != 1000 && check != 2000 && check !=4000){
		printf("FAT12 file system can support only 0.5, 1, 2 or 4 KB block size.\n");
		exit(1);
	}
	if(check == 500)	max_partition_size = 2;
	else if(check == 1000) max_partition_size = 4;
	else if(check == 2000) max_partition_size = 8;
	else 	max_partition_size = 16;
	file_system = filename;
}