#include <conio.h>
#include <dos.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#include <stdlib.h>
#include <sys\types.h>
#include <sys\stat.h>
#include <stdio.h>
#include <string.h>

void main(int argc, char **argv)
{
	FILE *fp;
	FILE *out;
	char file[80];
	int a, n=0, d1, d2, d3;
	int fl;
	long len, b=0;
	char ch='%';
	char files[12][30]={"c:\\back.pcx","c:\\intro.pcx","c:\\make.pcx","c:\\mintro.pcx",
					    "c:\\open.pcx","c:\\pc1.pcx","c:\\pc2.pcx","c:\\pc3.pcx","c:\\tile.pcx","c:\\win.pcx"};
	
	if(strcmp(argv[1],"42")!=0){ printf("Incorrect parameters"); exit(0);}
	_strset(file,0);
	fl = _open("tile.sdf", _O_RDONLY );
	if(fl==-1){ printf("Cant open tile.sdf"); getch(); exit(0); }
	len=_filelength(fl);_close(fl);
	
	fp=fopen("tile.sdf","rb");
	
	fseek(fp,3,SEEK_SET);
	for(a=0; a<10; a++){
		printf("%d%c ",(n+1)*10, ch);
		out=fopen(files[n++],"wb");
		putc(10,out);
		putc(5,out);
		putc(1,out);
		while(b<=len){
			d1=getc(fp);b++;
			if(d1==10){
				d2=getc(fp);b++;
				if(d2==5){
					d3=getc(fp);b++;
					if(d3==1){
						goto ex;
					}// end d3 if
					else{ putc(d1,out); putc(d2,out); putc(d3,out); }
				}// end d2 if
				else{ putc(d1,out); putc(d2,out); }
			}// end d1 if
			else putc(d1,out);
		
		}// end while
		ex:
		fclose(out);
	}
	fclose(fp);
	printf("  ...Done\nStarting game...");
}