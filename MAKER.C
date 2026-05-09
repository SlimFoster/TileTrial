#include <io.h>
#include <conio.h>
#include <direct.h>
#include <stdio.h>
#include <stdlib.h>
#include <dos.h>
#include <bios.h>
#include <fcntl.h>
#include <graph.h>
#include <black4.h>
#include <memory.h>
#include <malloc.h>
#include <math.h>
#include <process.h>
#include <setjmp.h>
#include <string.h>
#include <sys\types.h>
#include <sys\stat.h>
#include <time.h>

int Curx=0, Cury=0, Guyx=-1, Guyy=-1,  done=0, work[12][20], numlevs=0;

unsigned char boxnum=0, holnum=0;

pcx_picture intro, make;

sprite Nada, Cur, Guy, SGuy, Block, SBlock, Hole, SHole, Wall, SWall, Floor, SFloor;

int loadlevel(int level)
{
	int loop, nest;
	FILE *fn;
	
	fn=fopen("c:\\custom.lev", "rb");
    if(!fn){
    	printf("Custom.lev missing creating new custom level file");
    	fclose(fn);fn=fopen("c:\\custom.lev","wb"); putc(0,fn); fclose(fn);
    	return 0;
    }
    if(level==-1){ numlevs=getc(fn); fclose(fn); return 0; }
    fseek(fn,level*243+1,SEEK_CUR);
    getc(fn);
    Guyx=getc(fn)-1;
    Guyy=getc(fn)-1;
    holnum=boxnum=0;
    for(loop=0;loop<12;loop++)
    {
    	for(nest=0;nest<20;nest++){
    		work[loop][nest]=getc(fn);
    		if(work[loop][nest]==4) boxnum++;
    		else if(work[loop][nest]==3) holnum++;
    	}
    }
    work[Guyy][Guyx]=5;
    fclose(fn);
    return 0;
}

int delete(int level)
{
	FILE *lev;
	FILE *old;
	int x;
	
	rename("c:\\custom.lev","c:\\custom.tmp");
	lev=fopen("c:\\custom.lev","wb");
	old=fopen("c:\\custom.tmp","rb");
	
	putc(getc(old)-1,lev);
	for(x=1; x<243*level; x++) putc(getc(old),lev);
	
	fseek(old,243,SEEK_CUR);
	
	for(x=0; x<(numlevs-level)*243; x++) putc(getc(old),lev);
	
	fclose(lev);
	fclose(old);
	remove("c:\\custom.tmp");
	return 0;
}

int insert(void)
{
	FILE *lev;
	FILE *old;
	int x, y, level;
	
	rename("c:\\custom.lev","c:\\custom.tmp");
	lev=fopen("c:\\custom.lev","wb");
	old=fopen("c:\\custom.tmp","rb");
	fseek(old,1,SEEK_SET);
	
	printf("\nWhat level do you want to insert this level after: ");
	scanf("%d",&level);
	putc(numlevs,lev);
	for(x=0; x<243*(level+1); x++) putc(getc(old),lev);
	
	putc(holnum,lev);
	putc(Guyx+1,lev);
	putc(Guyy+1,lev);
	
	for(y=0; y<12; y++){
		for(x=0; x<20; x++){
			putc(work[y][x],lev);
		}
	}
	
	for(x=0; x<(numlevs-level)*243; x++) putc(getc(old),lev);
	
	fclose(lev);
	fclose(old);
	remove("c:\\custom.tmp");
	return 0;
}

int replace(int level)
{
	FILE *lev;
	FILE *old;
	int x, y;
	
	rename("c:\\custom.lev","c:\\custom.tmp");
	lev=fopen("c:\\custom.lev","wb");
	old=fopen("c:\\custom.tmp","rb");
	fseek(old,1,SEEK_SET);
	
	putc(numlevs,lev);
	if(level!=0) for(x=0; x<243*level; x++) putc(getc(old),lev);
	
	putc(holnum,lev);
	putc(Guyx+1,lev);
	putc(Guyy+1,lev);
	
	for(y=0; y<12; y++){
		for(x=0; x<20; x++){
			putc(work[y][x],lev);
		}
	}
	if(level!=numlevs){
		fseek(old,243,SEEK_CUR);
		for(x=0; x<(numlevs-level)*243; x++) putc(getc(old),lev);
	}
	
	fclose(lev);
	fclose(old);
	remove("c:\\custom.tmp");
	return 0;
}

void FScreen()
{
	int ix, iy;
	for(iy=0;iy<12;iy++)
	{
		for(ix=0;ix<20;ix++)
		{
			if(work[iy][ix]==0)
			{			
				Nada.y=iy<<4;
				Nada.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Nada, video_buffer, 0);
			}
				
            else if(work[iy][ix]==1)
			{
				Floor.y=iy<<4;
				Floor.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Floor, video_buffer, 0);	
			}
				
            else if(work[iy][ix]==2)
            {
				Wall.y=iy<<4;
				Wall.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Wall, video_buffer, 1);	
			}
			
			else if(work[iy][ix]==3)
			{
				Hole.y=iy<<4;
				Hole.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Hole, video_buffer, 0);	
			}
			
			else if(work[iy][ix]==4)
			{
				Block.y=iy<<4;
				Block.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Block, video_buffer, 0);	
			}
			
			else if(work[iy][ix]==5)
            {
				Guy.y=iy<<4;
				Guy.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Guy, video_buffer, 0);	
			}
			if(work[iy][ix]==7)
			{
				Cur.y=iy<<4;
				Cur.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Cur, video_buffer, 0);
			}
						
			else if(work[iy][ix]==8)
			{
				SFloor.y=iy<<4;
				SFloor.x=ix<<4;
				Sprite_Draw((sprite_ptr)&SFloor, video_buffer, 0);	
			}
				
            else if(work[iy][ix]==9)
            {
				SWall.y=iy<<4;
				SWall.x=ix<<4;
				Sprite_Draw((sprite_ptr)&SWall, video_buffer, 0);	
			}
			
			else if(work[iy][ix]==10)
			{
				SHole.y=iy<<4;
				SHole.x=ix<<4;
				Sprite_Draw((sprite_ptr)&SHole, video_buffer, 0);	
			}
			
			else if(work[iy][ix]==11)
			{
				SBlock.y=iy<<4;
				SBlock.x=ix<<4;
				Sprite_Draw((sprite_ptr)&SBlock, video_buffer, 0);	
			}
			
			else if(work[iy][ix]==12)
            {
				SGuy.y=iy<<4;
				SGuy.x=ix<<4;
				Sprite_Draw((sprite_ptr)&SGuy, video_buffer, 0);
			}
		}// end nested for for
	}// end 1st for
}

void main(int argc, char **argv)
{
	int x, y, l=0, level=300, finished=0, b=0, k=0;
	char files[12][30]={"c:\\back.pcx","c:\\intro.pcx","c:\\make.pcx","c:\\mintro.pcx",
					    "c:\\open.pcx","c:\\pc1.pcx","c:\\pc2.pcx","c:\\pc3.pcx","c:\\tile.pcx","c:\\win.pcx"};
	char *args[4];
	char a=0;
	
	loadlevel(-1);
	args[0]="extract.exe";
	args[1]="42";
	printf("\n");
	if(strcmp(argv[1],"42")) _spawnv(_P_WAIT,"extract.exe", args );
	
	_setvideomoderows( _TEXTC80, 50 );
	PCX_Init((pcx_picture_ptr)&make);
	PCX_Load("c:\\make.pcx", (pcx_picture_ptr)&make, 1);
	Sprite_Init((sprite_ptr)&Nada  ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Guy   ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Block ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Hole  ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Wall  ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Floor ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&SGuy  ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&SBlock,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&SHole ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&SWall ,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&SFloor,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Cur   ,0,0,16,16,0,0,0,0,0,0);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&SGuy  ,0,0,0);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&SBlock,0,0,1);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&SHole ,0,0,2);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&SWall ,0,0,3);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&SFloor,0,0,4);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&Cur   ,0,0,5);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&Guy   ,0,1,0);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&Block ,0,1,1);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&Hole  ,0,1,2);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&Wall  ,0,1,3);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&Floor ,0,1,4);
	PCX_Get_Sprite((pcx_picture_ptr)&make, (sprite_ptr)&Nada  ,0,1,5);
	
	_setvideomoderows( _TEXTC80, 50 );
	while(!finished){
	level=-3;
	for(y=0; y<12; y++){for(x=0; x<20; x++){work[y][x]=0;}}
	
	do{
		_clearscreen( _GCLEARSCREEN );
		_settextposition(1,1);
		_setbkcolor(1);_settextcolor(15);
		_outtext("                   At certain times you can press Esc to quit                   ");
		_outtext("********************************************************************************");
		_setbkcolor(0);_settextcolor(7);
		printf("\nDone you want to:\n\n\t\'l\' - Load a level\nor\n\t\'s\'- Start from scratch\n(l or s): ");
		k=getch();
		if(k==27) goto leave;
		else if(k=='s'){ boxnum=holnum=0; break; }
		else if(k=='l'){ if(loadlevel(level)==1) goto ex; break; }
	}while(1);
	
	if(k=='l')
	do{
		level=-3;
		_clearscreen( _GCLEARSCREEN );
		_settextposition(1,1);
		printf("There are 0-%d levels\nEnter the level number: ",numlevs);
		scanf("%d", &level);
	}while(level<0 || level>numlevs);
	
	for(y=0; y<12; y++) for(x=0; x<20; x++) work[y][x]=0;
	if(level!=-3) loadlevel(level);
	
	_clearscreen( _GCLEARSCREEN );
	_settextposition(1,1);
	
	Set_Graphics_Mode(0x13);
	
	PCX_Init((pcx_picture_ptr)&intro);
	//etch();goto de;
	PCX_Load("c:\\mintro.pcx", (pcx_picture_ptr)&intro,1);
	PCX_Show_Buffer((pcx_picture_ptr)&intro);
	PCX_Delete((pcx_picture_ptr)&intro);
	getch();
	
	over:
	PCX_Init((pcx_picture_ptr)&intro);
	PCX_Load("c:\\mintro.pcx", (pcx_picture_ptr)&intro,1);
	PCX_Delete((pcx_picture_ptr)&intro);
	PCX_Show_Buffer((pcx_picture_ptr)&intro);
	work[Cury][Curx]+=7;
	FScreen();
	
	while(!done){
		if(kbhit()){
			switch(getch()){
				case 72:{
					if(Cury!=0){
						work[Cury][Curx]-=7;Cury--;
						work[Cury][Curx]+=7;
					}
				} break;
				case 77:{
					if(Curx!=19){
						work[Cury][Curx]-=7;Curx++;
						work[Cury][Curx]+=7;
					}
				} break;
				case 80:{
					if(Cury!=11){
						work[Cury][Curx]-=7;Cury++;
						work[Cury][Curx]+=7;
					}
				} break;
				case 75:{
					if(Curx!=0){
						work[Cury][Curx]-=7;Curx--;
						work[Cury][Curx]+=7;
					}
				} break;
				case '0':{
					if(work[Cury][Curx]==10) holnum--;
					else if(work[Cury][Curx]==11) boxnum--;
					else if(work[Cury][Curx]==12){ Guyx=-1;Guyy=-1; }
					work[Cury][Curx]=7;
				}break;
				case '1':{
					if(work[Cury][Curx]==10) holnum--;
					else if(work[Cury][Curx]==11) boxnum--;
					else if(work[Cury][Curx]==12){ Guyx=-1;Guyy=-1; }
					work[Cury][Curx]=8;
				}break;
				case '2':{
					if(work[Cury][Curx]==10) holnum--;
					else if(work[Cury][Curx]==11) boxnum--;
					else if(work[Cury][Curx]==12){ Guyx=-1;Guyy=-1; }
					work[Cury][Curx]=9;
				}break;
				case '3':{
					if(work[Cury][Curx]==10) holnum--;
					else if(work[Cury][Curx]==11) boxnum--;
					else if(work[Cury][Curx]==12){ Guyx=-1;Guyy=-1; }
					work[Cury][Curx]=10; holnum++;
				}break;
				case '4':{
					if(work[Cury][Curx]==10) holnum--;
					else if(work[Cury][Curx]==11) boxnum--;
					else if(work[Cury][Curx]==12){ Guyx=-1;Guyy=-1; }
					work[Cury][Curx]=11; boxnum++;
				}break;
				case '5':{
					if(work[Cury][Curx]==10) holnum--;
					else if(work[Cury][Curx]==11) boxnum--;
					else if(work[Cury][Curx]==12) break;
					if(Guyy!=-1) work[Guyy][Guyx]=0;
					work[Cury][Curx]=12; Guyx=Curx; Guyy=Cury;
				}break;
				case 'a':{
					as:
					work[Cury][Curx]-=7;
					_setvideomoderows( _TEXTC80, 50 );
					if(boxnum<holnum){
						finished=done=0;
						printf("There are more holes than blocks");
						getch();
						Set_Graphics_Mode(0x13); goto over;
					}
					else if(Guyy==-1){
						finished=done=0;
						printf("You didn't place a guy anywhere");
						getch();
						Set_Graphics_Mode(0x13); goto over;
					}
					else{
						do{
						_clearscreen( _GCLEARSCREEN );
						_settextposition(1,1);
						printf("\nDone you want to:\n\n\t\'r\' - Replace a level with this one\nor\n\t\'i\'- Insert this level between levels\n(r or i): ");
						k=getch();
						if(k=='r' || k=='i' || k==27) break;
						}while(1);
						if(k==27) goto leave;
						else if(k=='r'){
							do{
								_clearscreen( _GCLEARSCREEN );
								_settextposition(1,1);
								printf("\nYou can save the level as 0-%d",numlevs);
								printf("\nOr save it as a new level %d: ",numlevs+1);
								scanf("%d",&level);
								if(level>=0 && level<=numlevs+1) break;
							}while(1);
							if(level==(numlevs+1)) numlevs++;
							if(replace(level)==1) goto ex;
						}// end else if
						else if(k=='i'){ numlevs++; if(insert()==1) goto ex; break; }
						done=1;
					}
				} break;
				case 's':{
					work[Cury][Curx]-=7;
					_setvideomoderows( _TEXTC80, 50 );
					if(boxnum<holnum){
						finished=done=0;
						printf("There are more holes than blocks");
						getch();
						Set_Graphics_Mode(0x13); goto over;
					}
					else if(Guyy==-1){
						finished=done=0;
						printf("You didn't place a guy anywhere");
						getch();
						Set_Graphics_Mode(0x13); goto over;
					}
					else if(level==-3) goto as;
					else{ if(replace(level)) goto ex; done=1; }
				} break;
				case 'd':
					if(delete(level)==1) goto ex;
					else numlevs--;
				case 27: goto leave; break;
				default: break;
			}
			FScreen();
		}
	}
	leave:
	_setvideomoderows( _TEXTC80, 50 );
	finished=done=0;
	_clearscreen( _GCLEARSCREEN );
	_settextposition(1,1);
	printf("Do you want to edit another level(y or n): ");
	while(1){
		done=0;
		a=getch();
		if(a=='n'){ finished=1; break; }
		if(a=='y'){level=300; break; }
		if(a==27) goto ex;
	}
	a='l';
	}
	
	ex:
	PCX_Delete((pcx_picture_ptr)&make);
	Sprite_Delete((sprite_ptr)&Nada);
	Sprite_Delete((sprite_ptr)&Guy);
	Sprite_Delete((sprite_ptr)&Block);
	Sprite_Delete((sprite_ptr)&Hole);
	Sprite_Delete((sprite_ptr)&Wall);
	Sprite_Delete((sprite_ptr)&Floor);
	Sprite_Delete((sprite_ptr)&SGuy);
	Sprite_Delete((sprite_ptr)&SBlock);
	Sprite_Delete((sprite_ptr)&SHole);
	Sprite_Delete((sprite_ptr)&SWall);
	Sprite_Delete((sprite_ptr)&SFloor);
	Sprite_Delete((sprite_ptr)&Cur);
	
	if(strcmp(argv[1],"42")==0) _spawnv(_P_OVERLAY,"tile.exe", args );
	else for(a=0; a<10; a++) remove(files[a]);
}