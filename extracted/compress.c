#include <conio.h>
#include <dos.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <sys\types.h>
#include <sys\stat.h>
#include <stdio.h>
#include <string.h>

void main(void)
{
	FILE *fp;
	FILE *out;
	int a, file, byte=0;
	unsigned long len, b;
	char files[12][11]={"back.pcx","intro.pcx","make.pcx","mintro.pcx",
					    "open.pcx","pc1.pcx","pc2.pcx","pc3.pcx","tile.pcx","win.pcx"};
	
	strcpy(files[0],"back.pcx");
	out=fopen("tile.sdf","wb");
	if(!out) exit(0);
	for(a=0; a<10; a++){
		file = _open(files[a], _O_RDONLY );
		if(file==-1){ printf("Cant open %s",files[a]); getch(); exit(0); }
		len=_filelength(file);_close(file);
		
		fp=fopen(files[a],"rb");
		for(b=0; b<len; b++){
			putc(getc(fp),out);
		}
		fclose(fp);
	}
	putc(10,out);putc(5,out);putc(1,out);
	fclose(out);
}