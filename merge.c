#include <conio.h>
#include <stdio.h>

void main(void)
{
	FILE *fp;
	FILE *cus;
	FILE *out;
	int levels, a;
	
	rename("allovem.lev","allovem.old");
	out=fopen("allovem.lev","wb");
	fp=fopen("allovem.old","rb");
	cus=fopen("custom.lev","rb");
	
	levels=getc(fp);
	putc(levels+(1+getc(cus)),out);
	for(a=0; a<243*(levels+1); a++) putc(getc(fp),out);
	
	fseek(cus,0,SEEK_SET);
	levels=getc(cus);
	
	for(a=0; a<243*(levels+1); a++) putc(getc(cus),out);
	
	fclose(fp);
	fclose(cus);
	fclose(out);
	remove("Allovem.old");
}