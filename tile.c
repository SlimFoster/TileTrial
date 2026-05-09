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
#include <string.h>
#include <time.h>

int Guyx, Guyy, boxnum, under[12][20], work[12][20], done=0, other=0, numlevs=0;

pcx_picture back, intro, stuff;
sprite Guy, Block, Hole, Wall, Floor, Fill;
int l=1, way=0;
char *args[4];

void FScreen();
void Draw(int);

void Delay( clock_t wait )
{
   clock_t goal;
   goal = wait + clock();
   while( goal > clock() )
      ;
}

int menue(void){
	pcx_picture pc1, pc2, pc3;
	int done=0, b=0, ret=0;
	
	args[0]="maker.exe";
	args[1]="42";

	Set_Graphics_Mode(0x13);
	PCX_Init((pcx_picture_ptr)&pc1);
	PCX_Load("graphics\\pc1.bmp", (pcx_picture_ptr)&pc1, 1);
	PCX_Show_Buffer((pcx_picture_ptr)&pc1);
	PCX_Init((pcx_picture_ptr)&pc2);
	PCX_Init((pcx_picture_ptr)&pc3);
	PCX_Load("graphics\\pc2.bmp", (pcx_picture_ptr)&pc2, 0);
	PCX_Load("graphics\\pc3.bmp", (pcx_picture_ptr)&pc3, 0);
	while(!done){
		if(kbhit()){
		switch(getch()){
			case 72:{
				if(b!=0) b--;
				switch(b){
					case 0: PCX_Show_Buffer((pcx_picture_ptr)&pc1); break;
					case 1: PCX_Show_Buffer((pcx_picture_ptr)&pc2); break;
					case 2: PCX_Show_Buffer((pcx_picture_ptr)&pc3); break;
				}
			} break;
			case 80:{
				if(b!=2) b++;
				switch(b){
					case 0: PCX_Show_Buffer((pcx_picture_ptr)&pc1); break;
					case 1: PCX_Show_Buffer((pcx_picture_ptr)&pc2); break;
					case 2: PCX_Show_Buffer((pcx_picture_ptr)&pc3); break;
				}
			} break;
			case 13: done=1; break;
			case 27: ret=1; goto er; break;
			default: break;
		}
		}
	}
	switch(b){
		case 0: l=1; break;
		case 1:{
		PCX_Delete((pcx_picture_ptr)&pc1); PCX_Delete((pcx_picture_ptr)&pc2);
		PCX_Delete((pcx_picture_ptr)&pc3); _spawnv(_P_OVERLAY,"maker.exe", args ); }break;
		case 2: l=2; break;
		default: break;
	}
	if(b==1) ret=2;
	
	er:
	PCX_Delete((pcx_picture_ptr)&pc1);
	PCX_Delete((pcx_picture_ptr)&pc2);
	PCX_Delete((pcx_picture_ptr)&pc3);
	return ret;
}

int loadlevel(int level)
{
	pcx_picture win;
	int loop, nest, d1, d2, x, y;
	FILE *fn; FILE *fp;

	if(l==1) fn=fopen("allovem.lev", "rb");
	else if(l==2) fn=fopen("custom.lev", "rb");
    if(!fn) {
		PCX_Delete((pcx_picture_ptr)&win);
		_setvideomode(3);
		printf("Error opening level file.\nMake sure that either the allovem.lev file or the custom.lev has not been moved or deleted");
		getch();
		return 1;
	}
	numlevs=getc(fn);
	if((level-1)>numlevs){
		fclose(fn);
		PCX_Init((pcx_picture_ptr)&win);
		PCX_Load("graphics\\win.bmp", (pcx_picture_ptr)&win, 1);
		for (loop=1; loop<25; loop++){
			for(nest=1; nest<6000; nest++){
				x=rand()%(loop<<4)+160-(loop<<3);
				y=rand()%(loop*10)+100-(loop*5);
				Write_Pixel(x,y,win.buffer[(y<<8)+(y<<6)+x]);
			}
		}
    	PCX_Show_Buffer((pcx_picture_ptr)&win);
	 	PCX_Delete((pcx_picture_ptr)&win);
    	getch();
		fp=fopen("boxes.dat","rb");d1=getc(fp);d2=getc(fp);fclose(fp);
		fp=fopen("boxes.dat","wb");
		if(l==1){ putc(1,fp); putc(d2,fp);}
		else if(l==2){ putc(d1,fp); putc(1,fp);}
		fclose(fp);
		return 2;
    }
    fseek(fn,(level-1)*243,SEEK_CUR);
    boxnum=getc(fn);
    Guyx=getc(fn)-1;
    Guyy=getc(fn)-1;
    for(loop=0;loop<12;loop++){
    	for(nest=0;nest<20;nest++){
    		under[loop][nest]=work[loop][nest]=getc(fn);
    		if(work[loop][nest]==4) under[loop][nest]=1;
    		else if(work[loop][nest]==5) under[loop][nest]=work[loop][nest]=1;
    	}
    }
    PCX_Show_Buffer((pcx_picture_ptr)&back);
    FScreen();
    fclose(fn);
    return(0);
}

void move(int dir)         	//1 is up, 2 is right, 3 is down and 4 is left
{
	way=dir;	
	switch (way)
	{
		case 1: // Up
		{
			Guy.curr_frame=0;Draw(5);
			if (Guyy!=0 && work[Guyy-1][Guyx]==1 || work[Guyy-1][Guyx]==3 || work[Guyy-1][Guyx]==6)
			{
				Draw(work[Guyy][Guyx]);
				Guyy--;
				Draw(5);
			}
			else if(Guyy!=0 && work[Guyy-1][Guyx]==4)
			{
				if (work[Guyy-2][Guyx]==1 || work[Guyy-2][Guyx]==6)
				{
					work[Guyy-2][Guyx]=4;
					work[Guyy-1][Guyx]=under[Guyy-1][Guyx];
					Guyy-=2;
					Draw(4);Guyy++;
					Draw(under[Guyy][Guyx]);Draw(5);Guyy++;
					Draw(under[Guyy][Guyx]);Guyy--;
				}
				else if (work[Guyy-2][Guyx]==3)
				{ 
					boxnum--;
					under[Guyy-2][Guyx]=work[Guyy-2][Guyx]=6; 
					work[Guyy-1][Guyx]=under[Guyy-1][Guyx];
					Guyy-=2;
					Draw(6);Guyy++;
					Draw(under[Guyy][Guyx]);Draw(5);Guyy++;
					Draw(under[Guyy][Guyx]);
					Guyy--;
				}
			}
		}break;	
			
        case 2: // Right
		{
			Guy.curr_frame=1;Draw(5);
			if (Guyx!=19 && work[Guyy][Guyx+1]==1 || work[Guyy][Guyx+1]==3 || work[Guyy][Guyx+1]==6)
			{
				Draw(work[Guyy][Guyx]);
				Guyx++;
				Draw(5);
			}
			else if(Guyx!=19 && work[Guyy][Guyx+1]==4)
			{
				if (work[Guyy][Guyx+2]==1 || work[Guyy][Guyx+2]==6)
				{
					work[Guyy][Guyx+2]=4;
					work[Guyy][Guyx+1]=under[Guyy][Guyx+1];
					Guyx+=2;
					Draw(4);Guyx--;
					Draw(under[Guyy][Guyx]);Draw(5);Guyx--;
					Draw(under[Guyy][Guyx]);Guyx++;
				}
				else if (work[Guyy][Guyx+2]==3)
				{ 
					boxnum--; 
					under[Guyy][Guyx+2]=work[Guyy][Guyx+2]=6; 
					work[Guyy][Guyx+1]=under[Guyy][Guyx+1];
					Guyx+=2;
					Draw(6);Guyx--;
					Draw(under[Guyy][Guyx]);Draw(5);Guyx--;
					Draw(under[Guyy][Guyx]);Guyx++;
				}
			}
		}break;
		
		case 3: // Down
		{
			Guy.curr_frame=2;Draw(5);
			if (Guyy!=11 && work[Guyy+1][Guyx]==1 || work[Guyy+1][Guyx]==3 || work[Guyy+1][Guyx]==6)
			{
				Draw(work[Guyy][Guyx]);
				Guyy++;
				Draw(5);
			}
			else if(Guyy!=11 && work[Guyy+1][Guyx]==4)
			{
				if (work[Guyy+2][Guyx]==1 || work[Guyy+2][Guyx]==6)
				{
					work[Guyy+2][Guyx]=4;
					work[Guyy+1][Guyx]=under[Guyy+1][Guyx];
					Guyy+=2;
					Draw(4);Guyy--;
					Draw(under[Guyy][Guyx]);Draw(5);Guyy--;
					Draw(under[Guyy][Guyx]);Guyy++;
				}
				else if (work[Guyy+2][Guyx]==3)
				{ 
					boxnum--;
					under[Guyy+2][Guyx]=work[Guyy+2][Guyx]=6; 
					work[Guyy+1][Guyx]=under[Guyy+1][Guyx];
					Guyy+=2;
					Draw(6);Guyy--;
					Draw(under[Guyy][Guyx]);Draw(5);Guyy--;
					Draw(under[Guyy][Guyx]);Guyy++;
				}
			}
		}break;
		
		case 4: // Left
		{
			Guy.curr_frame=3;Draw(5);
			if (Guyx!=0 && work[Guyy][Guyx-1]==1 || work[Guyy][Guyx-1]==3 || work[Guyy][Guyx-1]==6)
			{
				Draw(work[Guyy][Guyx]);
				Guyx--;
				Draw(5);
			}
			else if(Guyx!=0 && work[Guyy][Guyx-1]==4)
			{
				if (work[Guyy][Guyx-2]==1 || work[Guyy][Guyx-2]==6)
				{
					work[Guyy][Guyx-2]=4;
					work[Guyy][Guyx-1]=under[Guyy][Guyx-1];
					Guyx-=2;
					Draw(4);Guyx++;
					Draw(under[Guyy][Guyx]);Draw(5);Guyx++;
					Draw(under[Guyy][Guyx]);Guyx--;
				}
				else if (work[Guyy][Guyx-2]==3)
				{ 
					boxnum--; 
					under[Guyy][Guyx-2]=work[Guyy][Guyx-2]=6; 
					work[Guyy][Guyx-1]=under[Guyy][Guyx-1];
					Guyx-=2;
					Draw(6);Guyx++;
					Draw(under[Guyy][Guyx]);Draw(5);Guyx++;
					Draw(under[Guyy][Guyx]);Guyx--;
				}
			}
		}break;
        
        default:break;
    }
}

void Draw(int sprite)
{
	sprite_ptr sprt;
	char trans = 0;
	switch(sprite){
			
		case 1: sprt = &Floor; break;
		case 2: sprt = &Wall; break;
		case 3: sprt = &Hole; break;
		case 4:
			sprt = &Block;
			trans = 1;
			break;
		case 5:
			sprt = &Guy;
			trans = 1;
			break;
		case 6: sprt = &Fill; break;
		default: break;
	}
	sprt->y = Guyy<<4;
	sprt->x = Guyx<<4;
	Sprite_Draw(sprt, video_buffer,trans);
}

void FScreen()
{
	int ix, iy;
	
	PCX_Show_Buffer((pcx_picture_ptr)&back);
	for(iy=0;iy<12;iy++)
	{
		for(ix=0;ix<20;ix++)
		{
			switch(work[iy][ix]){
			case 1:
			{
				Floor.y=iy<<4;
				Floor.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Floor,video_buffer,0);
			} break;
			case 2:
            {
				Wall.y=iy<<4;
				Wall.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Wall,video_buffer,1);
			} break;
			case 3:
			{
				Hole.y=iy<<4;
				Hole.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Hole,video_buffer,0);	
			} break;
			case 4:
			{
				Floor.y=iy<<4;
				Floor.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Floor,video_buffer,0);
				Block.y=iy<<4;
				Block.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Block,video_buffer,1);	
			} break;
			case 6:
            {
				Fill.y=iy<<4;
				Fill.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Fill,video_buffer,0);	
			} break;
			default: break;
			}
		}
	}
	Guy.y=Guyy<<4;
	Guy.x=Guyx<<4;
	Sprite_Draw((sprite_ptr)&Guy,video_buffer,1);
}
            
void main(int argc, char **argv)
{
	FILE *last;
	int a=0, level=0, dir=1, index, nest, x, y;
	char files[12][30]={"graphics\\back.bmp","graphics\\intro.bmp","graphics\\make.bmp","graphics\\mintro.bmp",
					    "graphics\\open.bmp","graphics\\pc1.bmp","graphics\\pc2.bmp","graphics\\pc3.bmp","graphics\\tile.bmp","graphics\\win.bmp"};
	
	args[0]="extract.exe";
	args[1]="42";
	
	if(strcmp(argv[1],"42")!=0) _spawnv(_P_WAIT,"extract.exe", args );
	else if(strcmp(argv[1],"42")==0) goto men;
	
	Set_Graphics_Mode(0x13);
	PCX_Init((pcx_picture_ptr)&intro);
	PCX_Load("graphics\\open.bmp", (pcx_picture_ptr)&intro,1);
	PCX_Show_Buffer((pcx_picture_ptr)&intro);
	PCX_Delete((pcx_picture_ptr)&intro);
	Delay(2000);
	if(kbhit()) getch();
	men:
	a=menue();
	if(a==1) goto leave;
	else if(a==2) goto men;
	a=0;
	
	PCX_Init((pcx_picture_ptr)&intro);
	PCX_Load("graphics\\intro.bmp", (pcx_picture_ptr)&intro,1);
	PCX_Show_Buffer((pcx_picture_ptr)&intro);
	PCX_Delete((pcx_picture_ptr)&intro);
	getch();
	
	PCX_Init((pcx_picture_ptr)&back);
	PCX_Init((pcx_picture_ptr)&stuff);
	PCX_Load("graphics\\tile.bmp", (pcx_picture_ptr)&stuff,1);
	PCX_Load("graphics\\back.bmp", (pcx_picture_ptr)&back,1);
	Sprite_Init((sprite_ptr)&Guy,  0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Block,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Hole, 0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Wall, 0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Floor,0,0,16,16,0,0,0,0,0,0);
	Sprite_Init((sprite_ptr)&Fill, 0,0,16,16,0,0,0,0,0,0);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Guy,  0,0,0);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Guy,  1,1,0);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Guy,  2,2,0);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Guy,  3,3,0);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Block,0,0,1);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Fill, 0,1,1);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Hole, 0,0,2);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Wall, 0,1,2);
	PCX_Get_Sprite((pcx_picture_ptr)&stuff,(sprite_ptr)&Floor,0,2,2);

	nextlev:
	
	last=fopen("boxes.dat","rb");
	if(!last){
	 fclose(last);
	 last=fopen("boxes.dat","wb");putc(1,last);putc(1,last);
	 fclose(last);last=fopen("boxes.dat","rb");
	}
	if(l==1){ level=abs(getc(last)); other=abs(getc(last)); }
	else if(l==2){ other=abs(getc(last)); level=abs(getc(last)); }
	fclose(last);   
    
	PCX_Show_Buffer((pcx_picture_ptr)&back);
	
	a=loadlevel(level);
	if(a==1) goto leave;
	if(a==2) goto men1;
	Guy.curr_frame=2;
	while(!done)
	{
		if(kbhit())
		{
			switch(getch())
			{
				case 1: boxnum--; break;
				case 72:move(1);  break;
				case 77:move(2);  break;
				case 80:move(3);  break;
				case 75:move(4);  break;
			    case 'r':{
			    	for (index=1; index<25; index++){
						for(nest=1; nest<6000; nest++){
							x=rand()%(index<<4)+160-(index<<3);
							y=rand()%(index*10)+100-(index*5);
							Write_Pixel(x,y,back.buffer[(y<<8)+(y<<6)+x]);
						}
					}
	 				Delay(5);
			    	PCX_Show_Buffer((pcx_picture_ptr)&back);
			    	goto nextlev;
			    }break;
			    case 's':{
			    	last=fopen("boxes.dat","wb");
					if(l==1){ putc(1,last); putc(other,last); }
					if(l==2){ putc(other,last); putc(1,last); }
	 				fclose(last);
	 				for (index=1; index<25; index++){
						for(nest=1; nest<6000; nest++){
							x=rand()%(index<<4)+160-(index<<3);
							y=rand()%(index*10)+100-(index*5);
							Write_Pixel(x,y,back.buffer[(y<<8)+(y<<6)+x]);
						}
					}
	 				Delay(5);
			    	PCX_Show_Buffer((pcx_picture_ptr)&back);
	 				goto nextlev;
	 			}
			    case 27: goto men1; break;
			    default: break;
			}// end switch
			if(boxnum<=0){
				last=fopen("boxes.dat","wb");
				if(l==1){ putc(level+1,last); putc(other,last); }
				if(l==2){ putc(other,last); putc(level+1,last); }
	 			fclose(last);
	 			for (index=1; index<25; index++){
					for(nest=1; nest<6000; nest++){
						x=rand()%(index<<4)+160-(index<<3);
						y=rand()%(index*10)+100-(index*5);
						Write_Pixel(x,y,back.buffer[(y<<8)+(y<<6)+x]);
					}
				}
	 			PCX_Show_Buffer((pcx_picture_ptr)&back);
    			Delay(5);
	 			goto nextlev;
	 		}
		}// end if(kbhit())
	}
    goto leave;
    men1:
    PCX_Delete((pcx_picture_ptr)&back);
    PCX_Delete((pcx_picture_ptr)&stuff);
	Sprite_Delete((sprite_ptr)&Guy);
	Sprite_Delete((sprite_ptr)&Block);
	Sprite_Delete((sprite_ptr)&Hole);
	Sprite_Delete((sprite_ptr)&Wall);
	Sprite_Delete((sprite_ptr)&Floor);
	Sprite_Delete((sprite_ptr)&Fill);
	goto men;
    leave:
    for(a=0; a<10; a++) remove(files[a]);
    Set_Graphics_Mode(0x03);
}