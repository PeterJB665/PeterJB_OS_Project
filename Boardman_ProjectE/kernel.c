//Peter J Boardman 2026

void printString(char*);
void readString(char*);
void readSector(char*, int);
int readFile(char*, char*, int*);
int executeProgram(char*);
void terminate();
void writeSector(char*, int);
void deleteFile(char*);
void writeFile(char*,char*,int);
void killProcess(int);
void handleInterrupt21(int,int,int,int);
void waitOnProcess(int);


int processActive[8];
int processStackPointer[8];
int processWaitingOn[8];
int currentProcess;

main(){

	int i;

	//char buffer[13312]; /*this is the maximum size of a file*/
	//int sectorsRead;
	makeInterrupt21();
	//interrupt(0x21, 3, "messag", buffer, &sectorsRead); /*read the file into buffer*/
	//if(sectorsRead>0)
	//	interrupt(0x21, 0, buffer, 0, 0); /*print out the file*/
	//else
	//	interrupt(0x21,0,"messag not found\r\n",0,0); /*no sectors read? then print an error*/


	for (i = 0; i < 8; i++)
	{
		processActive[i] = 0;
		processStackPointer[i] = 0xff00;
		processWaitingOn[i] = -1;
	}
	currentProcess = -1;

	interrupt(0x21,8,"this is a test message","testmg",3);

	interrupt(0x21, 4, "shell",0,0);

	makeTimerInterrupt();

	while(1); /*hang up*/
}

void printString(char* chars)
{
	int i = 0;

	while (chars[i] != '\0')
	{
		char al = chars[i];
		char ah = 0xe;
		int ax = ah*256+al;
		interrupt(0x10,ax,0,0,0);
		i++;
	}
}

void readString(char* chars)
{
	int i = 0;
	char ch;


	while (1)
	{
		ch = (char)interrupt(0x16, 0x0000, 0,0,0);

		//checking for enter
		if (ch == 0x0d)
		{
			chars[i] = interrupt(0x10,0x0e00+0xa,0,0,0);
			chars[i+1] = interrupt(0x10,0x0e00+0x0,0,0,0);
			interrupt(0x10,0x0e00+0xd,0,0,0);
			break;
		}
		//checking for backspace
		else if (ch == 0x8)
		{
			if (i > 0)
			{
				i--;
				interrupt(0x10,0x0e00+0x08,0,0,0);
				interrupt(0x10,0x0e00+' ',0,0,0);
				interrupt(0x10,0x0e00+0x08,0,0,0);
			}
		}
		//checking for any other letter
		else
		{
			chars[i] = ch;
			i++;
			interrupt(0x10,0xe00+ch,0,0,0);
		}
	}
}


void readSector(char* buffer, int sector)
{
	int ah = 2;
	int al = 1;
	char* bx = buffer;
	int ch = 0;
	int cl = sector+1;
	int dh = 0;
	int dl = 0x80;

	int ax = ah * 256 + al;
	int cx = ch * 256 + cl;
	int dx = dh * 256 + dl;

	interrupt(0x13,ax,bx,cx,dx);
}

int readFile(char* fileName, char* buffer, int* sectorsRead)
{
	char dir[512];
	int fileEntry;
	int found = 0;
	int entry;
	int ch;
	int sectornumber;
	int j;

	readSector(dir,2);

	for(entry = 0; entry < 16; entry++)
	{
		fileEntry = entry*32;

		found = 1;

		for(ch = 0; ch < 6; ch++)
		{
			if (fileName[ch] != dir[fileEntry+ch])
			{
				found = 0;
				break;
			}
			if(fileName[ch] == 0)
			{
				break;
			}
		}
		if (found)
		{
			int count = 0;
			for (j = 0; j < 26; j++)
			{
				sectornumber=dir[fileEntry+6+j];
				if (sectornumber==0)
				{
					break;
				}
				readSector(buffer+512*j,sectornumber);
				count++;
			}
			*sectorsRead =  count;
			return count;
		}
	}
	*sectorsRead = 0;
	return 0;
}

int executeProgram(char* name)
{
	char buffer[13312];
	int sectorsRead;
	int i;
	int entry;
	int dataseg;
	int segment;

	interrupt(0x21, 3, name, buffer, &sectorsRead);
	if (sectorsRead > 0)
	{
		dataseg = setKernelDataSegment();
		entry = -1;
		for (i = 0; i < 8; i++)
		{
			if (processActive[i] == 0)
			{
				entry = i;
				break;
			}
		}
		restoreDataSegment(dataseg);

		if (entry == -1)
		{
			return;
		}

		segment = (entry + 2) * 0x1000;

		for (i = 0; i < sectorsRead*512; i++)
		{
			putInMemory(segment, i, buffer[i]);
		}

		initializeProgram(segment);

		dataseg = setKernelDataSegment();
		processActive[entry] = 1;
		processStackPointer[entry] = 0xff00;
		processWaitingOn[entry] = -1;
		restoreDataSegment(dataseg);

		return entry;

	}
	else
	{
		interrupt(0x21,0,"program not found\r\n",0,0); /*no sectors read? then print an error*/
		return -1;
	}
}

void terminate()
{
	int dataseg;
	int i;

	dataseg = setKernelDataSegment();
	processActive[currentProcess] = 0;

	for (i = 0; i < 8; i++)
	{
		if (processActive[i] == 2 && processWaitingOn[i] == currentProcess)
		{
			processActive[i] = 1;
			processWaitingOn[i] = -1;
		}
	}

	restoreDataSegment(dataseg);
	while (1);
}

void writeSector(char* buffer, int sector)
{
	int ah = 3;
	int al = 1;
	char* bx = buffer;
	int ch = 0;
	int cl = sector+1;
	int dh = 0;
	int dl = 0x80;

	int ax = ah * 256 + al;
	int cx = ch * 256 + cl;
	int dx = dh * 256 + dl;

	interrupt(0x13,ax,bx,cx,dx);
}

void deleteFile(char* filename)
{
	char dir[512];
	char map[512];
	int entry;
	int fileEntry;
	int ch;
	int found;
	int j;
	int sectornumber;

	readSector(dir, 2);
	readSector(map, 1);

	for (entry = 0; entry <16; entry++)
	{
		fileEntry = entry * 32;
		found = 0;

		for (ch = 0; ch < 6; ch++)
		{
			if (filename[ch] == dir[fileEntry + ch])
			{
				found++;
			}
			else
			{
				break;
			}
		}
		if (found == 6)
		{
			dir[fileEntry] = '\0';

			for (j = 0; j < 26; j++)
			{
				sectornumber = dir[fileEntry + 6 + j];
				if (sectornumber == 0)
				{
					break;
				}
				map[sectornumber] = 0;
			}

			writeSector(map, 1);
			writeSector(dir, 2);
			return;
		}
	}
}

void writeFile(char* buffer, char* filename, int numberOfSectors)
{
	char map[512];
	char dir[512];
	char* entry;
	int i;
	int j;
	int length = 0;
	int sector;

	while (filename[length] != '\0')
	{
		length++;
	}

	readSector(dir, 2);
	readSector(map, 1);
	entry = 0;

	for (i = 0; i < 16; i++)
	{
		if (dir[i*32] == '\0')
		{
			entry = &dir[i*32];
			break;
		}
	}
	if (entry == 0)
	{
		return;
	}

	for (i = 0; i < length; i++)
	{
		if(filename[i] == '\0')
		{
			break;
		}
		entry[i] = filename[i];
	}

	for (; i < 6; i++)
	{
		entry[i] = '\0';
	}

	for (i = length; i < 32; i++)
	{
		entry[i] = 0;
	}

	for (j = 0; j < numberOfSectors; j++)
	{
		sector = -1;
		for (i = 10; i < 512; i++)
		{
			if (map[i] == 0)
			{
				sector = i;
				break;
			}
		}
		if (sector == -1)
		{
			entry[0] =  '\0';
			return;
		}
		map[sector] = 0xFF;
		entry[6+j] = sector;

		writeSector(buffer + (j * 512), sector);
	}
	writeSector(map, 1);
	writeSector(dir, 2);
}

void handleTimerInterrupt(int segment, int sp)
{
	int dataseg;

	//printString("T");
	//printString("i");
	//printString("c");

	dataseg = setKernelDataSegment();

	if(currentProcess != -1)
	{
		processStackPointer[currentProcess] = sp;
	}

	while (1)
	{
		currentProcess++;
		if (currentProcess == 8)
		{
			currentProcess = 0;
		}
		if (processActive[currentProcess] == 1)
		{
			break;
		}

	}

	segment = (currentProcess + 2) * 0x1000;
	sp = processStackPointer[currentProcess];

	restoreDataSegment(dataseg);
	returnFromTimer(segment, sp);

}

void killProcess(int id)
{
	int dataseg;
	int i;

	if (id < 0 || id > 7)
	{
		return;
	}

	dataseg = setKernelDataSegment();

	processActive[id] = 0;
	processStackPointer[id] = 0xff00;

	for (i = 0; i < 8; i++)
	{
		if (processActive[i] == 2&& processWaitingOn[i] == id)
		{
			processActive[i] = 1;
			processWaitingOn[i] = -1;
		}
	}

	if (id == currentProcess)
	{
		while (1);
	}

	restoreDataSegment(dataseg);
}

void waitOnProcess(int id)
{
	int dataseg;

	if (id < 0 || id > 7)
	{
		return;
	}

	dataseg = setKernelDataSegment();

	if (id != currentProcess && processActive[id] == 1)
	{
		processWaitingOn[currentProcess] = id;
		processActive[currentProcess] = 2;
		restoreDataSegment(dataseg);
		while (1);
	}

	restoreDataSegment(dataseg);
}

void handleInterrupt21(int ax, char* bx, int cx, int dx)
{
	if (ax == 0)
	{
		printString(bx);
	}
	else if (ax == 1)
	{
		readString(bx);
	}
	else if (ax == 2)
	{
		readSector(bx, cx);
	}
	else if (ax == 3)
	{
		readFile(bx, cx, dx);
	}
	else if (ax == 4)
	{
		return executeProgram(bx);
	}
	else if (ax == 5)
	{
		terminate();
	}
	else if (ax == 6)
	{
		writeSector(bx,cx);
	}
	else if (ax == 7)
	{
		deleteFile(bx);
	}
	else if (ax == 8)
	{
		writeFile(bx,cx,dx);
	}
	else if (ax == 9)
	{
		killProcess((int)bx);
	}
	else if (ax == 10)
	{
		waitOnProcess((int)bx);
	}
	else
	{
		printString("ERROR: Incorrect Command.");
	}
}
