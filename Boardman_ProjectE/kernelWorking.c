void printString(char*);
int handleInterrupt21(int ax, int bx, int cx, int dx)
{
	return 0;
}
void handleTimerInterrupt(int segment, int stackPointer)
{

}

main()
{
	printString("AAAAAAA");

	while(1);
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
