#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <stdbool.h>
#include <unistd.h>
#define OP_COUNT 7
#define BLOCK_COUNT 4096

/* Directory Entry Table */
typedef struct{
	char name[9];
	char size[9];
	char modified_time[9];
	char modified_date[11];
	char first_block_address[5];
	char type[2];
}DEntry;

// Eklerken parent directory'sinin toplam size'ine ekleyeceğiz.
// Çıkarırken parent directorydeki toplam size'ından çıkaracağız.
void settingTimeAndDay(FILE *fptr);
void parentUpdates(int parent, int child, int size);
int updateAttributes(int parent, int child, int size);
void updateDel(int parent, int child, int size);
/* dumpe2fs  command functions */
void findFileName(int block_number);
void scanningBlocks(int parent);
/* del command functions */
int deleteAFile(int parent, int child);
int scanningDel(char* dir, int parent);
/* read command functions */
void readFileBlock(char *dir,char* filename, int parent);
void scanningRead(char* dir, char* filename, int parent);
/* write commands functions */
void paddingBlocks(int child);
void resetBlock(int child);
void freeBlock(int child,char* type);
int  testRoot(char* dir);
int scanningFromRoot(char* dir, char* filename, int parent);
int writeFileToRoot(char* filename,int index);
int createFileToRoot(char* dir, int parent);
/* dir command functions */
int detectFile(int parent, int child);
void scanningDir(char *dir,int parent);
void listChilds(int parent);
/* rmdir command function */
int scanningrmDir(char* dir,int parent);
void setParentBlock(int parent, char* child);
void freeChildBlock(int child);
int removeChildBlock(int parent);
int createChild(char *dir, char* dir_name);
int trackingFAT12(char* dir_name, int parent);
/* mkdir command function */
void buildDirectoryBlock(FILE* fptr, char* dirName);
DEntry buildNewEntry(char* dir, char* type);
int findTheUnusedBlock(char* dir);
int buildNewDirectory(FILE* fptr, char* dirName, char * type);
int searchInParentDirectory(char* dir, int parent);
void scanningmkDir(char* dir, int parent);
/* operation base functions */
void dirOperation(char *dir,int parent);
void mkDirOperation(char* dir,int parentBlockID);
void rmDirOperation(char* dir,int parent);
void dumpe2fsOperation();
void writeOperation(char* dir, char* filename);
void readOperation(char* dir, char* filename);
void delOperation(char* dir, int parent);
/* Firstly, Super block is read in file system...	*/
void firstlyReadSuperBlock();
/* Arguments error template for operations 	*/
void invalidError(char* operation, int argc, int count);
/* Operation is valid? */
int operationsIsValid(char* operation);
/* Input checking... */
int testFileNameSize(char* path);
void inputChecking(char** operation, int argc);
/*	Operation lists */
char* operations[OP_COUNT] = {"dir","mkdir","rmdir","dumpe2fs","write","read","del"};
/* 	The file name is stored a file system */
char* file_system;


/*	Super block variables	*/
char file_system_types [10];
int block_size;
int super_block_width;
char root_dir[50];
char fat_file[] = "fat12table.txt";
int file_num = 0, dir_num = 1;

int 
main(int argc, char* argv[]){
	if(argc!=3 && argc!=4 && argc !=5){
		printf("Please enter the three, four or five arguments! Try again.\n");
		exit(1);
	}
	file_system = argv[1];
	firstlyReadSuperBlock();
	inputChecking(&argv[2],argc);
	return 0;
}


void 
inputChecking(char** operation, int argc){
	int operation_type = operationsIsValid(operation[0]);
	if(operation_type == 0){
		invalidError(operation[0],argc,4);
		if(testFileNameSize(operation[1])==0){
			printf("File name size cant be greater than 8 or Path is wrong. Try again.\n");
			exit(1);
		}
		dirOperation(&operation[1][1],0);
	}
	else if(operation_type == 1){
		invalidError(operation[0],argc,4);
		if(testFileNameSize(operation[1])==0){
			printf("File name size cant be greater than 8 or Path is wrong. Try again.\n");
			exit(1);
		}
		mkDirOperation(&operation[1][1],0);
	}
	else if(operation_type == 2){
		invalidError(operation[0],argc,4);
		if(testFileNameSize(operation[1])==0){
			printf("File name size cant be greater than 8 or Path is wrong. Try again.\n");
			exit(1);
		}
		rmDirOperation(&operation[1][1],0);
	}
	else if(operation_type == 3){
		invalidError(operation[0],argc,3);
		dumpe2fsOperation();
	}
	else if(operation_type == 4){
		invalidError(operation[0],argc,5);
		if(testFileNameSize(operation[1])==0){
			printf("File name size cant be greater than 8 or Path is wrong. Try again.\n");
			exit(1);
		}
		writeOperation(&operation[1][1],operation[2]);
	}
	else if(operation_type == 5){
		invalidError(operation[0],argc,5);
		if(testFileNameSize(operation[1])==0){
			printf("File name size cant be greater than 8 or Path is wrong. Try again.\n");
			exit(1);
		}
		readOperation(&operation[1][1],operation[2]);
	}
	else if(operation_type == 6){
		invalidError(operation[0],argc,4);
		if(testFileNameSize(operation[1])==0){
			printf("File name size cant be greater than 8 or Path is wrong. Try again.\n");
			exit(1);
		}
		delOperation(&operation[1][1], 0);
	}
}

void 
dumpe2fsOperation(){
	FILE* fptr;
	int count;
	char buff[4];
	printf("Block count = 4096\n");
	printf("Block size  = %4d\n",block_size);

	count = 0;
	printf("-------------------------------------------------------------------------\n");
	printf("Free blocks indexes are: ");
	fptr = fopen(fat_file,"r");
	while(fscanf(fptr,"%s",buff)>0){
		if(strcmp(buff,"XXXX")==0)
			printf("%d ",count);
		if(count % 25 == 0)
			printf("\n");
		count++;
	}
	printf("\n");
	fclose(fptr);

	printf("-------------------------------------------------------------------------\n");
	scanningBlocks(0);
	printf("Number of directories in file system = %d\n", dir_num);
	printf("Number of files in file system = %d\n", file_num);

	printf("-------------------------------------------------------------------------\n");
	printf("Occupied blocks indexex are: \n");
	printf("   0. block -> \\(root)  directory.\n");

	count = 0;
	fptr = fopen(fat_file,"r");
	while(fscanf(fptr,"%s",buff)>0){
		if(strcmp(buff,"XXXX")!=0)
			findFileName(count);
		count++;
	}
	fclose(fptr);
}

/*
	Directory entrylerindeki bilgiler güncellenmelidir... del,write,rmddir güncellendi...(!)
	Blockların hepsi dolarsa ne olur...
	Dosya okur yazarken UTF-8 format kullanılmalıdır. (Bu bilgi raporda belirtilmelidir. çok bayt alıyorlar. block azmış gibi gözüküyor.)
	Dosyalar ve directorylerde  X, # ve | karakterleri olmamalı testFilenamesize fonksiyonu
*/

/* 	Directory dosyaları için en fazla bir blok tutulacak şekilde planlandı...	*/
void 
dirOperation(char *dir,int parent){
	if(strcmp(dir,"")==0)
		listChilds(0);
	else
		scanningDir(dir,parent);
}

void 
mkDirOperation(char* dir, int parent){
	if(strcmp(dir,"")==0){
		printf("Operation error: there is a root directory!\n");
		exit(1);
	}
	else
		scanningmkDir(dir,parent);
}

void 
rmDirOperation(char* dir,int parent){
	if(strcmp(dir,"")==0){
		printf("Operation error: You can't remove the root directory!\n");
		exit(1);
	}
	else{
		scanningrmDir(dir,parent);
		printf("%s directory is removed!\n",dir);
	}
}

void 
delOperation(char* dir, int parent){
	if(strcmp(dir,"")==0){
		printf("Path is a directory, not a file. Try again.\n");
		exit(1);
	}
	else{
		// Root directory deki dosyaları siler.
		if(testRoot(dir) == 1){
 			int child = trackingFAT12(dir, parent);
		 	if(child == -1){
				printf("There is no directory or file entry.\n");
				exit(1);
			}
			if(detectFile(parent,child)!=0)
				deleteAFile(parent,child);
			else{
				printf("Path is a directory, not a file. Try again.\n");
				exit(1);				
			}
		}
		else
			scanningDel(dir,0);
		printf("%s file is deleted!\n",dir);
	}
}

void 
writeOperation(char* dir, char* filename){
	int i;
	if(strcmp(dir,"")==0){
		printf("Path is root directory. Try again.\n");
		exit(1);
	}
	else{
		/*	Kök dizin ise, recursion yok.	*/
		if(testRoot(dir) == 1){
			int child = trackingFAT12(dir,0);
			
			if(child == -1)
				child = createFileToRoot(dir, 0);
			else{
				if(detectFile(0,child)==0){
					printf("Path isn't a file. Try again.\n");
					exit(1);
				}
				else
					paddingBlocks(child);
			}
			//printf("->%s\n",filename);
			updateAttributes(0,child,writeFileToRoot(filename,child));
			// parent blockdaki, child'in zaman, saat, size bilgileri değişmelidir....
		}
		else
			scanningFromRoot(dir,filename,0);
	}
}

void 
readOperation(char* dir, char* filename){
	/*  Root directory okunamaz... */
	if(strcmp(dir,"")!=0 ){
		/*	Root directory içerisinde dosya ise, recursion yok.	*/
		if(testRoot(dir) == 1){
			int child = trackingFAT12(dir,0);
			if(child == -1){
				printf("There is no directory or file entry.\n");
				exit(1);
			}
			if(detectFile(0, child)!=0)
				readFileBlock(dir ,filename, child);
			else{
				printf("%s is a directory, not a file.\n",dir);
				exit(1);
			}
		}
		else
			scanningRead(dir,filename,0);
	}
	else
		printf("You can't read root directory!\n");
}

/*--------------------OTHER HELPER FUNCTIONS--------------------*/

void 
firstlyReadSuperBlock(){
	FILE *fptr;
	int length = 0;
	if((fptr = fopen(file_system,"r"))==NULL){
		printf("File system isn't found. Please check your directory.\n");
		exit(1);
	}
	/*	Super block is reading...		*/
	fscanf(fptr,"%s %d %s",file_system_types,&block_size,root_dir);

	/*	Super block' width is length bytes	*/
	length += strlen(file_system_types) + 1;
	length +=5;
	length += strlen(root_dir) + 1;
	super_block_width = length;
	fclose(fptr);

	if((fptr = fopen(fat_file,"r"))==NULL){
		printf("Fat table isn't found in your directory. Please check your directory.\n");
		exit(1);
	}
	fclose(fptr);
}

void 
invalidError(char* operation, int argc,int count){
	if(argc != count){
		printf("%s operation should takes %d arguments to work.\n",operation,count);
		exit(1);
	}
}

int 
operationsIsValid(char*operation){
	int i;
	for(i=0; i < OP_COUNT; ++i){
		if(strcmp(operations[i],operation)==0)
			break;
	}
	if(i == OP_COUNT){
		printf("Invalid operation type! try again.\n");
		exit(1);
	}
	return i;
}

/*--------------MKDIR OPERATION HELPER FUNCTIONS------------*/

void 
scanningmkDir(char* dir, int parent){
	char dir_name[8];
	int child_block;
	int i = createChild(dir,dir_name);
	if((child_block = searchInParentDirectory(dir_name,parent))!=-1){
		if(strcmp(dir_name,dir)!=0)
			scanningmkDir(&dir[i+1],child_block);
	}
}

int
searchInParentDirectory(char* dir, int parent){
	FILE* fptr;
	char parent_block[block_size];
	int limit;
	int jump_bytes = super_block_width + parent * block_size;
	int found=-1;
	int i = 0;
	int j = 0;

	fptr = fopen(file_system,"r+");
	fseek(fptr, jump_bytes, SEEK_SET);
	// Eğer ki parent iki blok ise ? döngüde sürekli okunmalıdır.
	fscanf(fptr,"%s",parent_block);
	limit = strlen(parent_block);

	while(parent_block[i]!='*' && i < limit - 45){
			DEntry item;
			char fit_name[9];

			// Eğer directory bloğu doluysa yeni dizin oluşturmaz. Blok doludur.
			if(parent_block[i]!='*' && i >= limit - 91){
				printf("Directory block capacity is full!\n");
				printf("Directory wasn't created.\n");
				exit(1);
			}

			else{
				strncpy(item.name,&parent_block[i],8);
				/*	Fitting the name 	*/
				for(j=0;j<8;++j)
					if(item.name[j]!='X')
						break;
				strcpy(fit_name,&item.name[j]);
				fit_name[8-j]='\0';

				i += 9;
				strncpy(item.size,&parent_block[i],8);
				i += 9;
				strncpy(item.modified_time,&parent_block[i],8);
				i += 9;
				strncpy(item.modified_date,&parent_block[i],10);
				i += 11;
				strncpy(item.first_block_address,&parent_block[i],4);
				i += 5;
				strncpy(item.type,&parent_block[i],1);
				i += 2;

				if(strcmp(fit_name,dir)==0){
					int index;
					sscanf(item.first_block_address,"%d",&index);
					found = index;
					break;
				}
			}
	}
	// If directory isnt found, create a directory entry in this block.
	if(found == -1){
		jump_bytes += i;
		fseek(fptr, jump_bytes, SEEK_SET);
		found = buildNewDirectory(fptr,dir, "1\0");
		printf("%s directory is created.\n",dir);
	}
	fclose(fptr);
	return found;
}

int 
buildNewDirectory(FILE* fptr, char* dirName, char* type){
	int bound = 7;
	int first_block;
  	DEntry item = buildNewEntry(dirName,type);

	// directory filename
  	int starting = strlen(dirName);
  	strcpy(&item.name[8 - starting],dirName);
/*
	printf("%s\n",item.name);
	printf("%s\n",item.size);
	printf("%s\n",item.modified_time);
	printf("%s\n",item.modified_date);
	printf("%s\n",item.first_block_address);
	printf("%s\n",item.type);
*/
	fprintf(fptr,"%s",item.name);
	fprintf(fptr,"%s","#");

	fprintf(fptr,"%s",item.size);
	fprintf(fptr,"%s","#");

	fprintf(fptr,"%s",item.modified_time);
	fprintf(fptr,"%s","#");

	fprintf(fptr,"%s",item.modified_date);
	fprintf(fptr,"%s","#");

	fprintf(fptr,"%s",item.first_block_address);
	fprintf(fptr,"%s","#");

	fprintf(fptr,"%s",item.type);
	fprintf(fptr,"%s","|");

	sscanf(item.first_block_address,"%d",&first_block);

	/*	Directory'nin sahip oldukları .. . entrylerini oluşturma...	*/
//	int jump_bytes = super_block_width + first_block * block_size;
//	printf("J = %d\n",jump_bytes);
//	fseek(fptr,jump_bytes,SEEK_SET);
//	buildDirectoryBlock(fptr,".");
//	buildDirectoryBlock(fptr,"..");

	// new directory
	return first_block;
}

DEntry 
buildNewEntry(char* dir,char* type){
	DEntry item;
	time_t rtime;
  	struct tm * current_time;
  	char year[5];
	int block_address;

	strcpy(item.name, "XXXXXXXX\0");
	strcpy(item.size, "XXXXXXX0\0");
	strcpy(item.modified_time, "XX:XX:XX\0");
	strcpy(item.modified_date, "XX/XX/XXXX\0");
	strcpy(item.first_block_address,"0000\0");
	strcpy(item.type,type);

	time(&rtime);
	current_time = localtime(&rtime);

	//	Modified time
	if(current_time->tm_hour < 10){
		char temp[1];
		item.modified_time[0]='0';
		sprintf(temp,"%d",current_time->tm_hour);
		item.modified_time[1] = temp[0];
	}
	else{
		char temp[2];
		sprintf(temp,"%d",current_time->tm_hour);
		strcpy(item.modified_time,temp);
	}
	item.modified_time[2]=':';


	if(current_time->tm_min < 10){
		char temp[1];
		item.modified_time[3]='0';
		sprintf(temp,"%d",current_time->tm_min);
		item.modified_time[4] = temp[0];
	}
	else{
		char temp[2];
		sprintf(temp,"%d",current_time->tm_min);
		strcpy(&item.modified_time[3],temp);	
	}
	item.modified_time[5]=':';

	if(current_time->tm_sec < 10){
		char temp[1];
		item.modified_time[6]='0';
		sprintf(temp,"%d",current_time->tm_sec);
		item.modified_time[7] = temp[0];
	}
	else{
		char temp[2];
		sprintf(temp,"%d",current_time->tm_sec);
		strcpy(&item.modified_time[6],temp);		
	}

	// Modified date 	

	if(current_time->tm_mday < 10){
		char temp[1];
		item.modified_date[0] = '0';
		sprintf(temp,"%d",current_time->tm_mday);
		item.modified_date[1] = temp[0];
	}
	else{
		char temp[2];
		sprintf(temp,"%d",current_time->tm_mday);
		strcpy(item.modified_date,temp);
	}
	item.modified_date[2] = '/';

	if(current_time->tm_mon < 9){
		char temp[1];
		item.modified_date[3] = '0';
		sprintf(temp,"%d",current_time->tm_mon + 1);
		item.modified_date[4] = temp[0];
	}
	else{
		char temp[2];
		sprintf(temp,"%d",current_time->tm_mon + 1);
		strcpy(&item.modified_date[3],temp);	
	}
	item.modified_date[5] = '/';
	// printf("%s\n",item.modified_date);

	sprintf(year,"%d",(current_time->tm_year + 1900));
	strcpy(&item.modified_date[6],year);

	//	First block address 	

	// first block number  of new created directory
	block_address = findTheUnusedBlock(dir);

	if(block_address < 10)
		item.first_block_address[3] = '0' + block_address;

	else if(block_address < 100){
		item.first_block_address[3] = '0' + (block_address % 10);
		item.first_block_address[2] = '0' + (block_address / 10);
	}	
	else if(block_address < 1000){
		item.first_block_address[3] = '0' + (block_address % 10);
		item.first_block_address[2] = '0' + ((block_address % 100) / 10);
		item.first_block_address[1] = '0' + (block_address / 100);
	}
	else{
		item.first_block_address[3] = '0' + (block_address % 10);
		item.first_block_address[2] = '0' + ((block_address % 100) / 10);
		item.first_block_address[1] = '0' + ((block_address % 1000) / 100);
		item.first_block_address[0] = '0' + (block_address / 1000);	
	}

	return item;
}

/*	Full or available...	*/
int 
findTheUnusedBlock(char* dir){
	FILE* fptr = fopen(fat_file,"r+");
	char buff[4];
	int i = 0;
	while(fscanf(fptr,"%s",buff)>0){
		if(strcmp(buff,"XXXX")==0){
			fseek(fptr,-4,SEEK_CUR);
			printf("Selected block = %dth for %s.\n",i, dir);
			fprintf(fptr,"%s","XX-1");
			break;
		}
		i++;
	}
	fclose(fptr);

	if(i != 4095){
		return i;
	}
	else{
		printf("File system is full! New directory cannot be created.\n");
		exit(1);		
	}
}

void 
buildDirectoryBlock(FILE* fptr, char* dirName){
	time_t rtime;
  	struct tm * current_time;
	int bound = 7;
	int j;
	// root directory filename
	if(strlen(dirName)==2)
		bound=6;

	for(j=0;j<bound;++j)	
		fprintf(fptr,"%c",'X');
	fprintf(fptr,"%s",dirName);	

	fprintf(fptr,"%s","#");
	// root directory size = 0 in the starting...
	for(j=0;j<7;++j)	
		fprintf(fptr,"%c",'X');
	fprintf(fptr,"%c",'0');	
	fprintf(fptr,"%s","#");

	time(&rtime);
	current_time = localtime(&rtime);
	// last modified time for root directory...
	if(current_time->tm_hour < 10)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_hour);
	fprintf(fptr,"%s",":");
	
	if(current_time->tm_min < 10)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_min);
	fprintf(fptr,"%s",":");

	if(current_time->tm_sec < 10)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_sec);
	fprintf(fptr,"%s","#");

	// last modified date  for root directory...
	if(current_time->tm_mday < 10)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_mday);
	fprintf(fptr,"%s","/");

	if(current_time->tm_mon < 9)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_mon + 1);
	fprintf(fptr,"%s","/");
	fprintf(fptr,"%d",current_time->tm_year + 1900);
	fprintf(fptr,"%s","#");

	// first block number = 0
	for(j=0;j<4;++j)
		fprintf(fptr,"%c",'0');	
	fprintf(fptr,"%s","#");
	fprintf(fptr,"1");
	fprintf(fptr,"%s","|");
}

int  
createChild(char *dir, char* dir_name){
	int i;
	for(i=0;dir[i]!='\0';++i){
		if(dir[i]=='\\'){
			dir_name[i] = '\0';
			return i;
		}
		dir_name[i] = dir[i];
	}
	dir_name[i] = '\0';
	return i;
}


/*--------------RMDIR OPERATION HELPER FUNCTIONS------------*/

int 
scanningrmDir(char* dir,int parent){
	char dir_name[8];
	int child_block;

	int i = createChild(dir,dir_name);
 	child_block = trackingFAT12(dir_name, parent);

	if(child_block == -1){
		printf("There is no directory or file entry.\n");
		exit(1);
	}

	if(strcmp(dir_name,dir)!=0){
		int result = scanningrmDir(&dir[i+1],child_block);
		parentUpdates(parent,child_block,-1 * result);
		return result;
	}
	else{
		/* Silinecek path bir directory olmalıdır. Dosya olmamalıdır.*/
		if(detectFile(parent, child_block)==0){
			/*Childden itibaren silmek...*/
			int result = removeChildBlock(child_block);
			/*Parenttan silmek için...*/
			setParentBlock(parent,dir_name);
			return result;
		}
		else{
			printf("Selected path is a regular file, not directory! Try again.\n");
			exit(1);
		}
	}
}

void 
setParentBlock(int parent, char* child){
	FILE* fptr = fopen(file_system,"r+");
	char parent_block[block_size];
	int jump = super_block_width + parent * block_size;
	int i = 0,j;
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",parent_block);
	int limit = strlen(parent_block);

	DEntry item;
	while(i < limit - 45){
			char fit_name[9];
			strncpy(item.name,&parent_block[i],8);
			
			/*	Fitting the name 	*/
			for(j=0;j<8;++j)
				if(item.name[j]!='X')
					break;
			strcpy(fit_name,&item.name[j]);
			fit_name[8-j]='\0';

			i += 9;
			i += 9;
			i += 9;
			i += 11;
			strncpy(item.first_block_address,&parent_block[i],4);
			i += 5;
			i += 2;

			if(strcmp(fit_name, child)==0){
				int index;
				sscanf(item.first_block_address,"%d",&index);
				freeChildBlock(index);
				break;
			}
	}
	jump = super_block_width + parent * block_size + i - 45;
	fseek(fptr,jump,SEEK_SET);
	for(i = 0; i < 45 ; ++i)
		fprintf(fptr,"%s","*");

	fclose(fptr);
}

int  
removeChildBlock(int parent){
	FILE* fptr = fopen(file_system,"r");
	char parent_block[block_size];
	int jump = super_block_width + parent * block_size;
	int i = 0,j;
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",parent_block);
	int limit = strlen(parent_block);
//	printf("parent %d\n",parent);
	fclose(fptr);

	while(parent_block[i]!='*' && i < limit - 45){
		char first_block[5];
		char name[9];
		char type;
		int index;
		char fit_name[9];

		strncpy(name,&parent_block[i],8);			
		/*	Fitting the name 	*/
		for(j=0;j<8;++j)
			if(name[j]!='X')
				break;
		strcpy(fit_name,&name[j]);
		fit_name[8-j]='\0';

		i += 9;
		i += 9;
		i += 9;
		i += 11;
		strncpy(first_block,&parent_block[i],4);
		first_block[4] = '\0';
		i += 5;
		type = parent_block[i];
		i += 2;
		sscanf(first_block,"%d",&index);
		// Eğer directory ise, bir alt dizine inmeliyiz. Dosya ise inmeye gerek yok.
//		printf("-->%c\n",type);
		if(type == '1'){
			int result = removeChildBlock(index);
			freeChildBlock(index);
			return result;
		}
		else{
			return deleteAFile(parent, index);
		}
	}

}

void 
freeChildBlock(int child){
	int jump = super_block_width + child * block_size;
	FILE* fptr = fopen(file_system,"r+");
	char buff[block_size];
	int i;

	fseek(fptr,jump,SEEK_SET);
	for(i=0;i<block_size - 1;++i)
		fprintf(fptr,"%s","*");
	fprintf(fptr,"%s","\n");

	fclose(fptr);

	fptr = fopen(fat_file,"r+");
	fseek(fptr,5 * child,SEEK_SET);
	fprintf(fptr,"%s","XXXX\n");
	fclose(fptr);
}

int 
trackingFAT12(char* dir, int parent){
	FILE* fptr;
	char parent_block[block_size];
	int j;
	int limit;
	int jump;
	int i = 0;
	int found = -1;
	// parent block is reading...
	fptr = fopen(file_system,"r");
	jump = super_block_width + parent * block_size;
	fseek(fptr,jump,SEEK_CUR);

	fscanf(fptr,"%s",parent_block);
	limit = strlen(parent_block);

	while(i < limit - 45){
			DEntry item;
			char fit_name[9];
			strncpy(item.name,&parent_block[i],8);
			
			/*	Fitting the name 	*/
			for(j=0;j<8;++j)
				if(item.name[j]!='X')
					break;
			strcpy(fit_name,&item.name[j]);
			fit_name[8-j]='\0';

			i += 9;
			i += 9;
			i += 9;
			i += 11;
			strncpy(item.first_block_address,&parent_block[i],4);
			i += 5;
			i += 2;

			if(strcmp(fit_name,dir)==0){
				int index;
				sscanf(item.first_block_address,"%d",&index);
				found = index;
				break;
			}
	}
/*
	if(found == -1){
		printf("There is no directory or file entry.\n");
		exit(1);
	}
*/
	fclose(fptr);
	return found;
}

/*---------------DIR OPERATION HELPER FUNCTIONS-------------*/

void 
scanningDir(char *dir,int parent){
	char dir_name[8];
	int child_block;
	
	int i = createChild(dir,dir_name);
 	child_block = trackingFAT12(dir_name, parent);

	if(child_block == -1){
		printf("There is no directory or file entry.\n");
		exit(1);
	}

	if(strcmp(dir,dir_name)!=0)
		scanningDir(&dir[i+1],child_block);
	else{
		// Eğer parent bir dosya ismi ise içini görüntülememelidir.
		if(detectFile(parent, child_block)==0)
			listChilds(child_block);
		else{
			printf("Selected path is a regular file, not directory! Try again.\n");
			exit(1);
		}
	}
}

int 
detectFile(int parent, int child){
	FILE* fptr = fopen(file_system,"r");
	char parent_block[block_size];
	int jump = super_block_width + parent * block_size;
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",parent_block);
	int limit = strlen(parent_block);
	int result = 0;
	int i = 0;
	while(i < limit - 45){
		char status[5];
		char type;
		int number;
		i += 9;
		i += 9;
		i += 9;
		i += 11;
		strncpy(status,&parent_block[i],4);
		status[4] = '\0';
		sscanf(status,"%d",&number);
		i += 5;
		type = parent_block[i];
		i += 2;
		if(number == child){
			if(type == '0')
				result = 1;
			break;
		}
	}
	fclose(fptr);
	return result;
}

void 
listChilds(int parent){
	FILE* fptr = fopen(file_system,"r");
	char parent_block[block_size];
	int jump = super_block_width + parent * block_size;
	int i = 0,j;
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",parent_block);
	int limit = strlen(parent_block);

	while(i < limit - 45){
		char item[8];
		char fit_name[9];
		strncpy(item,&parent_block[i],8);
		
		/*	Fitting the name 	*/
		for(j=0;j<8;++j)
			if(item[j]!='X')
				break;
		strcpy(fit_name,&item[j]);
		fit_name[8-j]='\0';

		i += 9;
		i += 9;
		i += 9;
		i += 11;
		i += 5;
		i += 2;
		
		if(item[j] != '*')
			printf("%s ",fit_name);
	}
	printf("\n");
	fclose(fptr);
}

/*---------------WRITE OPERATION HELPER FUNCTIONS-------------*/


int 
scanningFromRoot(char* dir, char* filename, int parent){
	char dir_name[8];
	int child;
	int result = 0;
	int i = createChild(dir,dir_name);
	child = trackingFAT12(dir_name,parent);
	//printf("%s\n",dir);
	if(strcmp(dir,dir_name)!=0){
		if(child == -1){
			printf("There is no directory or file entry.\n");
			exit(1);
		}
		result = scanningFromRoot(&dir[i+1],filename,child);
		parentUpdates(parent,child,result);
		return result;
		// parent blockdaki, child'in zaman, saat, size bilgileri değişmelidir....
	}
	else{
		if(child == -1)
			child = createFileToRoot(dir, parent);
		else{
			if(detectFile(parent,child)==0){
				printf("Path isn't a file. Try again.\n");
				exit(1);
			}
			else
				paddingBlocks(child);
		}
		// printf("%d\n",child);
		return updateAttributes(parent,child,writeFileToRoot(filename,child));
		// parent blockdaki, child'in zaman, saat, size bilgileri değişmelidir....
	}
}

int 
updateAttributes(int parent, int child, int size){
	FILE *fptr;
	char buff[block_size];
	int jump;
	int i = 0;
	int limit;
	int result = 0;

	int size_index = 0;

	fptr = fopen(file_system, "r+");
	jump = super_block_width + parent * block_size;
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",buff);
	limit = strlen(buff);

	while(i < (limit - 45)){
		char entrySize[8];
		char first[32];
		char old_size[10];
		int capacity;
		int index;
		int old;
		i += 9;
		size_index = i;
		strncpy(old_size,&buff[i],8);
		old_size[9]='\0';
		i += 9;
		i += 9;
		i += 11;
		strncpy(first,&buff[i],4);
		i += 5;
		i += 2;
		sscanf(first,"%d",&index);
		if(index == child){
			char fill[10];
			int length;
			int j;
			/* Size güncelleme....*/
			// Dosya'nın size'ını alan fonksiyon
			// new_size - old_size = size.... 
			for(j=0;j<8;++j){
				if(old_size[j] != 'X')
					break;
			}	
			sscanf(&old_size[j],"%d",&old);
			result = size-old;

			sprintf(entrySize,"%d",size);
			length = strlen(entrySize);
			for(j=0;j<8-length;++j)
				fill[j] = 'X';
			strcpy(&fill[j],entrySize);
			fill[8]='\0';
			fseek(fptr,jump + size_index,SEEK_SET);
			fprintf(fptr,"%s",fill);

			settingTimeAndDay(fptr);
			break;
		}
	}

	fclose(fptr);
	return result;
}

void 
settingTimeAndDay(FILE *fptr){
	time_t rtime;
  	struct tm * current_time;

	time(&rtime);
	current_time = localtime(&rtime);

	fseek(fptr,1,SEEK_CUR);			
	if(current_time->tm_hour < 10)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_hour);
	fprintf(fptr,"%s",":");
	
	if(current_time->tm_min < 10)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_min);
	fprintf(fptr,"%s",":");

	if(current_time->tm_sec < 10)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_sec);
	
	/* Gün güncelleme....*/
	fseek(fptr,1,SEEK_CUR);	
	if(current_time->tm_mday < 10)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_mday);
	fprintf(fptr,"%s","/");

	if(current_time->tm_mon < 9)
		fprintf(fptr,"%s","0");
	fprintf(fptr,"%d",current_time->tm_mon + 1);
	fprintf(fptr,"%s","/");
	fprintf(fptr,"%d",current_time->tm_year + 1900);
}

void 
parentUpdates(int parent, int child, int size){
	FILE *fptr;
	char buff[block_size];
	int jump;
	int i = 0;
	int limit;
	int result = 0;

	int size_index = 0;

	fptr = fopen(file_system, "r+");
	jump = super_block_width + parent * block_size;
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",buff);
	limit = strlen(buff);

	while(i < (limit - 45)){
		char entrySize[8];
		char first[32];
		char old_size[10];
		int capacity;
		int index;
		int old;
		i += 9;
		size_index = i;
		strncpy(old_size,&buff[i],8);
		old_size[9]='\0';
		i += 9;
		i += 9;
		i += 11;
		strncpy(first,&buff[i],4);
		i += 5;
		i += 2;
		sscanf(first,"%d",&index);
		if(index == child){
			char fill[10];
			int length;
			int j;
			/* Size güncelleme....*/
			// Dosya'nın size'ını alan fonksiyon
			// new_size - old_size = size.... 
			for(j=0;j<8;++j){
				if(old_size[j] != 'X')
					break;
			}	
			sscanf(&old_size[j],"%d",&old);
			result = old + size;

			sprintf(entrySize,"%d",result);
			length = strlen(entrySize);
			for(j=0;j<8-length;++j)
				fill[j] = 'X';
			strcpy(&fill[j],entrySize);
			fill[8]='\0';
			fseek(fptr,jump + size_index,SEEK_SET);
			fprintf(fptr,"%s",fill);

			settingTimeAndDay(fptr);
			break;
		}
	}

	fclose(fptr);
}


int 
writeFileToRoot(char* filename, int child){
	FILE *fptr,*datptr;
	char buff[block_size];
	int jump = super_block_width + child * block_size;
	int count = 0;
	int i;
	datptr = fopen(file_system, "r+");
	fseek(datptr,jump,SEEK_SET);

	fptr = fopen(filename,"r");
	if(fptr==NULL){
		printf("There isn't this file in your directory! Try again.");
		exit(1);
	}
	int n;
	while((n=fread(buff,sizeof(char),block_size - 1,fptr))>0){
		buff[n]='\0';
		for(i = 0; i < n;++i){
			if(buff[i]=='\n')
				buff[i]='~';
		}
		fwrite(buff,sizeof(char),n,datptr);
		//fprintf(datptr,"%s",buff);
		if(n==block_size - 1){
			char temp[5] = "XXXX";
			int index = findTheUnusedBlock("same file or directory");
			int jump = super_block_width + index * block_size;
			fseek(datptr,jump,SEEK_SET);

			FILE* tptr = fopen(fat_file,"r+");
			jump = 5 * child;
			fseek(tptr,jump,SEEK_SET);

			index++;
			if(index < 10)
				temp[3] = '0' + index;

			else if(index < 100){
				temp[3] = '0' + (index % 10);
				temp[2] = '0' + (index / 10);
			}	
			else if(index < 1000){
				temp[3] = '0' + (index % 10);
				temp[2] = '0' + ((index % 100) / 10);
				temp[1] = '0' + (index / 100);
			}
			else{
				temp[3] = '0' + (index % 10);
				temp[2] = '0' + ((index % 100) / 10);
				temp[1] = '0' + ((index % 1000) / 100);
				temp[0] = '0' + (index / 1000);	
			}
			temp[4]='\0';
			fprintf(tptr,"%s\n",temp);
			child = index - 1;
			fclose(tptr);
		}
		count += n;
	}

	fclose(fptr);
	fclose(datptr);
	return count;
}

int 
createFileToRoot(char* dir, int parent){
	int jump = super_block_width + parent * block_size;
	FILE* fptr;
	char buff[block_size];
	int i = 0;
	fptr = fopen(file_system,"r+");
	int limit;
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",buff);
	limit = strlen(buff);
	int index=-1, j;

	/*	Dizin içinde ikinci dosya bulunamaz...	*/
	while(buff[i]!='*' && i < (limit - 45)){
		DEntry item;
		char fit_name[9];
		strncpy(item.name,&buff[i],8);
			
		/*	Fitting the name 	*/
		for(j=0;j<8;++j)
			if(item.name[j]!='X')
				break;
		strcpy(fit_name,&item.name[j]);
		fit_name[8-j]='\0';

		i += 9;
		strncpy(item.size,&buff[i],8);
		i += 9;
		strncpy(item.modified_time,&buff[i],8);
		i += 9;
		strncpy(item.modified_date,&buff[i],10);
		i += 11;
		strncpy(item.first_block_address,&buff[i],4);
		i += 5;
		strncpy(item.type,&buff[i],1);
		i += 2;
		if(strcmp(fit_name,dir)==0){
			sscanf(item.first_block_address,"%d",&index);
			break;
		}
	}

	if(index ==-1){
		i= jump+i;
		fseek(fptr,i,SEEK_SET);
		index = buildNewDirectory(fptr, dir, "0\0");
	}
	fclose(fptr);
	return index;
}

int  
testRoot(char* dir){
	int i;
	int count=0;
	for(i=0;dir[i]!='\0';++i){
		if(dir[i]=='\\')
			count++;
	}
	if(count == 0)
		return 1;
	else
		return 0;
}


void 
paddingBlocks(int child){
	// fattable döngüsü olacak...
	// ilk bloğu silinmeyecek geri kalan silip hepsi resetlenecek...
	FILE* fptr = fopen(fat_file,"r+");
	int jump = 5 * child;
	fseek(fptr,jump,SEEK_SET);
	char buff[5];
	int index;
	int i;
	int count = 0;
	while(1){
		fscanf(fptr,"%s",buff);
		buff[4]='\0';
		for(i=0;buff[i]!='\0';++i){
			if(buff[i]!='X')
				break;
		}
		sscanf(&buff[i],"%d",&index);
		// printf("%d\n",child);

		if(index == -1){
			resetBlock(child);
			if(count != 0)
				freeBlock(child,"XXXX");
			break;
		}
		else{
			resetBlock(child);
			if(count != 0)
				freeBlock(child,"XXXX");
			else
				freeBlock(child,"XX-1");
			child = index - 1;
		}

		count++;
	}
	fclose(fptr);
}

/* Ascii olmayan karakterlerin üstünden yazarken problem oluyor. */
void 
resetBlock(int child){
	FILE* fptr = fopen(file_system,"r+");
	int jump = super_block_width + child * block_size;
	char buff[block_size+1];
	int i;
	fseek(fptr,jump,SEEK_SET);
	// printf("%d\n",jump);
	for(i=0;i<block_size - 1;++i)
		buff[i]='*';
	buff[i]='\0';
	fwrite(buff,sizeof(char),i,fptr);
	fclose(fptr);

}

/*free block XXXX*/
void 
freeBlock(int child, char* empty){
	FILE* fptr;
	int jump;
	jump = 5 * child;
	fptr = fopen(fat_file,"r+");
	fseek(fptr,jump,SEEK_SET);
	fprintf(fptr,"%s\n",empty);
	fclose(fptr);
}

/*---------------READ OPERATION HELPER FUNCTIONS-------------*/

void 
readFileBlock(char *dir,char* filename, int child){
	char buff[5];
	int jump;
	int length_text = 0;
	FILE* fptr = fopen(fat_file,"r");
	if(child == -1){
		printf("There is no directory or file entry.\n");
		exit(1);
	}
	jump = 5 * child;
	fseek(fptr,jump,SEEK_SET);

	// Dosya sistemindeki dosyanın içeriğini okuma kısmıdır.
	FILE* iptr = fopen(filename,"w");
	if(iptr==NULL){
		printf("There isn't this file in your directory! Try again.\n");
		exit(1);
	}
	while(fscanf(fptr,"%s",buff)>0){
		FILE *ptr;
		char clear[5];
		char content[block_size + 1];
		int i;
		// Dosya sistemindeki dosyanın bir bloğunun fd 'ını ayarlama kısmıdır.
		int jump_system = super_block_width + child * block_size;
		ptr = fopen(file_system,"r");
		fseek(ptr,jump_system,SEEK_SET);
		fscanf(ptr,"%s",content);
		fclose(ptr);
		
		for(i = 0; i < block_size;++i){
			if(content[i]=='*')
				break;
			if(content[i]=='~')
				content[i]='\n';
		}
		content[i]='\0';

		fseek(iptr,length_text,SEEK_SET);
		fprintf(iptr,"%s",content);

		length_text += strlen(content);

		// fat tablosundaki dosyanın bloklarını takip etme sırasıdır.
		if(strcmp(buff,"XX-1")!=0){
			for(i = 0;i < 4; ++i){
				if(buff[i]!='X')
					clear[i]=buff[i];
				else
					clear[i]='0';
			}
			clear[4]='\0';
			sscanf(clear,"%d",&child);
			// Sonraki block elde edilir...
			child = child -1;
			jump = 5 * child;
			fseek(fptr,jump,SEEK_SET);
		}
		else{
			break;
		}
	}
	printf("%s file is copied to %s file.\n",dir, filename);
	fclose(iptr);
	fclose(fptr);
}

void 
scanningRead(char* dir, char* filename, int parent){
	char dir_name[8];
	int i = createChild(dir,dir_name);
	int child = trackingFAT12(dir_name,parent);
	if(child == -1){
		printf("There is no directory or file entry.\n");
		exit(1);
	}
	if(strcmp(dir,dir_name)!=0)
		scanningRead(&dir[i+1],filename,child);
	else{
		if(detectFile(parent, child)!=0)
			readFileBlock(dir_name,filename,child);
		else{
			printf("%s is a directory, not a file.\n",dir);
			exit(1);
		}
	}
}

/*---------------DEL OPERATION HELPER FUNCTIONS-------------*/

int 
scanningDel(char* dir, int parent){
	char dir_name[8];
	int i = createChild(dir,dir_name);
	int child = trackingFAT12(dir_name,parent);
	int result;

	if(child == -1){
		printf("There is no directory or file entry.\n");
		exit(1);
	}

	if(strcmp(dir,dir_name)!=0){
		result = scanningDel(&dir[i+1],child);
		updateDel(parent,child,result);
		return result;
	}
	else{
		if(detectFile(parent,child)!=0)
			return deleteAFile(parent, child);
		else{
			printf("Path is a directory, not a file. Try again.\n");
			exit(1);
		}
	}
}

// dosya sisteminde parenttaki girdisi silinecek, ilk önce blok numarası okunup
// sonra o blok numarasından başlayarak tüm blokları temizleyecek.
int  
deleteAFile(int parent, int child){
	FILE *fptr, *tptr;
	char buff[block_size];
	char queue[5];
	int limit;
	int jump = super_block_width + parent * block_size;
	int i = 0;
	int index;
	int offset;
	int post;
	int result=0;

	fptr = fopen(file_system,"r+");
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",buff);
	fclose(fptr);
	limit = strlen(buff);

	/*	Dosya entrisinden block addresi almalıyız	*/
	while(i < limit - 45){
		char block_address[4];
		char size[10];
		int j = 0;

		i += 9;
		strncpy(size,&buff[i],8);
		i += 9;
		i += 9;
		i += 11;
		strncpy(block_address,&buff[i],4);
		sscanf(block_address,"%d",&index);
		i += 5;
		i += 2;
		
		if(index == child){
			for(j = 0; j < 8; ++j)
				if(size[j] != 'X')
					break;
			size[8]='\0';
			sscanf(&size[j],"%d",&result);
			break;
		}
	}

	
	/* Parent directory'sinden dosyanın entrisini silme kısmı*/
	offset= i - 45;
	fptr = fopen(file_system,"r+");
	fseek(fptr,jump + offset,SEEK_SET);
//	printf("%d\n",jump + offset);
	strcpy(buff,"*********************************************");
 	fprintf(fptr,"%s",buff);
	fclose(fptr);

	// fat12 tablosundan ve dosya sisteminden, silinecek dosyanın bloklarını serbest bırakmalıyız.
	while(1){
		int start;
		tptr = fopen(fat_file,"r+");
		fseek(tptr,5 * index,SEEK_SET);
		fscanf(tptr,"%s",queue);
		for(i=0;i<4;++i){
			if(queue[i]!='X')
				break;
		}
		queue[4] = '\0';
		sscanf(&queue[i],"%d",&post);

		start = super_block_width + index * block_size;
		fptr = fopen(file_system,"r+");
		fseek(fptr,start,SEEK_SET);
		strcpy(buff,"*");
		for(i=0;i<block_size - 1;++i)
			fprintf(fptr,"%s",buff);
		fprintf(fptr,"%s","\n");
		fclose(fptr);
		if(post == -1){
			fseek(tptr,5 * index,SEEK_SET);
			fprintf(tptr,"%s\n","XXXX");
			fclose(tptr);
			break;
		}
		else{
			fseek(tptr,5 * index,SEEK_SET);
			fprintf(tptr,"%s\n","XXXX");
			index = post - 1;
		}
	}
	return result;
}

void 
updateDel(int parent, int child, int size){
	FILE *fptr;
	char buff[block_size];
	int jump;
	int i = 0;
	int limit;
	int result = 0;

	int size_index = 0;

	fptr = fopen(file_system, "r+");
	jump = super_block_width + parent * block_size;
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",buff);
	limit = strlen(buff);

	while(i < (limit - 45)){
		char entrySize[8];
		char first[32];
		char old_size[10];
		int capacity;
		int index;
		int old;
		i += 9;
		size_index = i;
		strncpy(old_size,&buff[i],8);
		old_size[9]='\0';
		i += 9;
		i += 9;
		i += 11;
		strncpy(first,&buff[i],4);
		i += 5;
		i += 2;
		sscanf(first,"%d",&index);
		if(index == child){
			char fill[10];
			int length;
			int j;
			/* Size güncelleme....*/
			// Dosya'nın size'ını alan fonksiyon
			// new_size - old_size = size.... 
			for(j=0;j<8;++j){
				if(old_size[j] != 'X')
					break;
			}	
			sscanf(&old_size[j],"%d",&old);
			result = old - size;

			sprintf(entrySize,"%d",result);
			length = strlen(entrySize);
			for(j=0;j<8-length;++j)
				fill[j] = 'X';
			strcpy(&fill[j],entrySize);
			fill[8]='\0';
			fseek(fptr,jump + size_index,SEEK_SET);
			fprintf(fptr,"%s",fill);

			settingTimeAndDay(fptr);
			break;
		}
	}

	fclose(fptr);

}


/*-------------DUMPE2FS OPERATION HELPER FUNCTIONS-----------*/

void 
findFileName(int block_number){
	FILE* fptr;
	char buff[block_size];
	int length;
	int jump = super_block_width + block_number * block_size;
	int i = 0;
	int index;

	fptr=fopen(file_system,"r");
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",buff);
	length = strlen(buff);

	while(i < length - 45){
		char block_address[4];
		char type;
		char fit_name[8];
		char fname[8];
		int j;

		strncpy(fname,&buff[i],8);
		/*	Fitting the name 	*/
		for(j=0;j<8;++j)
			if(fname[j]!='X')
				break;
		strcpy(fit_name,&fname[j]);
		fit_name[8-j]='\0';
		i += 9;
		i += 9;
		i += 9;
		i += 11;
		strncpy(block_address,&buff[i],4);
		i += 5;
		type = buff[i];
		i += 2;
		// Dizin ise entryleri oku, indexi bul.
		if(type == '1'){
			sscanf(block_address,"%d",&index);
			printf("%4d. block -> %8s directory.\n",index, fit_name);
		}
		else if(type == '0'){
			FILE *regular;
			char next[4];
			sscanf(block_address,"%d",&index);
			while(1){
				regular = fopen(fat_file, "r");
				jump = index * 5;
				fseek(regular,jump,SEEK_SET);
				fscanf(regular,"%s",next);
				if(strcmp(next,"XX-1")==0){
					printf("%4d. block -> %8s regular file.\n",index, fit_name);
					break;
				}
				else{
					int next_val;
					for(j = 0; j < 4; ++j)
						if(next[j]!='X')
							break;
					sscanf(&next[j],"%d",&next_val);
					printf("%4d. block -> %8s regular file.\n",index, fit_name);
					index = next_val - 1;
				}
				fclose(regular);
			}
		}
	}
	fclose(fptr);
}

void 
scanningBlocks(int parent){
	int jump = super_block_width + parent * block_size;
	FILE *fptr;
	/* .. ve . dizinleri yüzünden sonsuz loop'a giriyordu, o directoryler olmazsa 0'la */
	int i = 0;
	int length;
	char buff[block_size];

	fptr = fopen(file_system,"r");
	fseek(fptr,jump,SEEK_SET);
	fscanf(fptr,"%s",buff);
	fclose(fptr);
	length = strlen(buff);

	while(i < length - 45){	
		char type;
		char  next[5];
		i += 9;
		i += 9;
		i += 9;
		i += 11;
		strncpy(next,&buff[i],4);
		next[4]='\0';
		i += 5;
		type=buff[i];
		i += 2;
		if(type=='1'){
			int index;
			sscanf(next,"%d",&index);
			dir_num++;
			scanningBlocks(index);
		}
		else if(type=='0')
			file_num++;
	}
}

/* Dosya adı uzunluklarını ölçüyor... */
int
testFileNameSize(char* path){
	int i;
	int count = 0;
	int success = 1;

	if(path[0]!='\\')
		return 0;
	for(i = 0; path[i]!='\0' ; ++i){
		if(path[i]=='\\'){
			if(count > 8){
				success = 0;
				break;
			}
			count = 0;
		}
		else if(path[i]=='X' ||  path[i]=='|'){
			printf("File name doesn't include "" X or | "" characters \n");
			exit(1);
		}
		else
			count++;
	}
	return success;
}
