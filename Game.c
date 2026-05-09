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
#include <time.h>
#include <vesa.h>
            
jmp_buf nextlev;

int Guyx, Guyy, boxnum, work[12][20], under[12][20], done=0;

pcx_picture back, intro, stuff;
sprite Guy, Block, Hole, Wall, Floor, Fill;


void FScreen();

loadlevel(int level)
{
	int loop, nest;
	FILE *fn;
	
	fn=fopen("allovem.lev", "rb");
    if(!fn){_setvideomode(_DEFAULTMODE);printf("Error opening level file.\nMake sure that the file 'Allovem.lev' has not been moved or deleted");exit(0); }
    fseek(fn,(level-1)*243,SEEK_SET);
    boxnum=getc(fn);
    if(boxnum==9){remove("boxes.dat");done=1; return 0;}
    Guyx=getc(fn)-1;
    Guyy=getc(fn)-1;
    for(loop=0;loop<12;loop++)
    {
    	for(nest=0;nest<20;nest++)
    		under[loop][nest]=work[loop][nest]=getc(fn);
    		if(under[loop][nest]==5){ work[loop][nest]=under[loop][nest]=1; }
    }
    FScreen();
    return 0;
}

void move(int way)         	//1 is up, 2 is right, 3 is down and 4 is left
{
	
	switch (way)
	{
		case 1:
		{
			if (work[Guyy-1][Guyx]==1 || work[Guyy-1][Guyx]==3 || work[Guyy-1][Guyx]==6)
			{
				work[Guyy][Guyx]=under[Guyy][Guyx];
				work[Guyy-1][Guyx]=5;
				Guyy--;
			}
			else if(work[Guyy-1][Guyx]==4)
			{
				if (work[Guyy-2][Guyx]==1)
				{
					work[Guyy-2][Guyx]=4;
					work[Guyy-1][Guyx]=5;
					under[Guyy-1][Guyx]=work[Guyy][Guyx]=1;
					Guyy--;
				}
				else if (work[Guyy-2][Guyx]==3)
				{ 
					under[Guyy-2][Guyx]=work[Guyy-2][Guyx]=6; 
					boxnum--; 
					work[Guyy-1][Guyx]=5;
					under[Guyy-1][Guyx]=work[Guyy][Guyx]=1;
					Guyy--;
				}
			}				
			Guy.curr_frame=0;
		}break;	
			
        case 2:
		{
			if (work[Guyy][Guyx+1]==1 || work[Guyy][Guyx+1]==3 || work[Guyy][Guyx+1]==6)
			{
				work[Guyy][Guyx]=under[Guyy][Guyx];
				work[Guyy][Guyx+1]=5;
				Guyx++;
			}
			else if(work[Guyy][Guyx+1]==4)
			{
				if (work[Guyy][Guyx+2]==1)
				{
					work[Guyy][Guyx+2]=4;
					work[Guyy][Guyx+1]=5;
					under[Guyy][Guyx+1]=work[Guyy][Guyx]=1;
					Guyx++;
				}
				else if (work[Guyy][Guyx+2]==3)
				{ 
					under[Guyy][Guyx+2]=work[Guyy][Guyx+2]=6; 
					boxnum--; 
					work[Guyy][Guyx+1]=5;
					under[Guyy][Guyx+2]=work[Guyy][Guyx]=1;
					Guyx++;
				}
			}
			Guy.curr_frame=1;
		}break;
		
		case 3:
		{
			if (work[Guyy+1][Guyx]==1 || work[Guyy+1][Guyx]==3 || work[Guyy+1][Guyx]==6)
			{
				work[Guyy][Guyx]=under[Guyy][Guyx];
				work[Guyy+1][Guyx]=5;
				Guyy++;
			}
			else if(work[Guyy+1][Guyx]==4)
			{
				if (work[Guyy+2][Guyx]==1)
				{
					work[Guyy+2][Guyx]=4;
					work[Guyy+1][Guyx]=5;
					under[Guyy+1][Guyx]=work[Guyy][Guyx]=1;
					Guyy++;
				}
				else if (work[Guyy+2][Guyx]==3)
				{ 
					under[Guyy+2][Guyx]=work[Guyy+2][Guyx]=6; 
					boxnum--; 
					work[Guyy+1][Guyx]=5;
					under[Guyy+1][Guyx]=work[Guyy][Guyx]=1;
					Guyy++;
				}
			}
			Guy.curr_frame=2;
		}break;
		
		case 4:
		{
			if (work[Guyy][Guyx-1]==1 || work[Guyy][Guyx-1]==3 || work[Guyy][Guyx-1]==6)
			{
				work[Guyy][Guyx]=under[Guyy][Guyx];
				work[Guyy][Guyx-1]=5;
				Guyx--;
			}
			else if(work[Guyy][Guyx-1]==4)
			{
				if (work[Guyy][Guyx-2]==1)
				{
					work[Guyy][Guyx-2]=4;
					work[Guyy][Guyx-1]=5;
					under[Guyy][Guyx-1]=work[Guyy][Guyx]=1;
					Guyx--;
				}
				else if (work[Guyy][Guyx-2]==3)
				{ 
					under[Guyy][Guyx-2]=work[Guyy][Guyx-2]=6; 
					boxnum--; 
					work[Guyy][Guyx-1]=5;
					under[Guyy][Guyx-1]=work[Guyy][Guyx]=1;
					Guyx--;
				}
			}
			Guy.curr_frame=3;
		}break;
        
        default:break;
    }
	FScreen();
}

void FScreen()
{
	int ix, iy;
	
	Create_Double_Buffer(200);
	PCX_Copy_To_Buffer((pcx_picture_ptr)&back,double_buffer);
	
	for(iy=0;iy<12;iy++)
	{
		for(ix=0;ix<20;ix++)
		{
			switch(work[iy][ix]){
			
			case 1:
			{
				Floor.y=iy<<4;
				Floor.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Floor,double_buffer,255);
			} break;
			case 2:
            {
				Wall.y=iy<<4;
				Wall.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Wall,double_buffer,255);	
			} break;
			case 3:
			{
				Hole.y=iy<<4;
				Hole.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Hole,double_buffer,255);	
			} break;
			case 4:
			{
				Floor.y=iy<<4;
				Floor.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Floor,double_buffer,255);
				Block.y=iy<<4;
				Block.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Block,double_buffer,255);	
			} break;
			case 6:
            {
				Fill.y=iy<<4;
				Fill.x=ix<<4;
				Sprite_Draw((sprite_ptr)&Fill,double_buffer,255);	
			} break;
			default: break;
			}
		}
	}
	/*switch(under[Guyy][Guyx]){
		case 3:
			Hole.y=iy<<4;
			Hole.x=ix<<4;
			Sprite_Draw((sprite_ptr)&Hole,double_buffer,255);break;
		case 1:
			Floor.y=iy<<4;
			Floor.x=ix<<4;
			Sprite_Draw((sprite_ptr)&Floor,double_buffer,255);break;
		case 6:
			Fill.y=iy<<4;
			Fill.x=ix<<4;
			Sprite_Draw((sprite_ptr)&Fill,double_buffer,255);break;
		default:break;
	}*/
	
	Guy.y=Guyy<<4;
	Guy.x=Guyx<<4;
	Sprite_Draw((sprite_ptr)&Guy,double_buffer,255);
	
	Display_Double_Buffer(double_buffer,0);
	Delete_Double_Buffer();
}	
            
            
void main(void)
{   
	FILE *last;
	int a, x, y, index, nest, level=0, dir=1;
	//char pcxfiles[12][12]={"back.pcx","comp.pcx","company.pcx","intro.pcx","make.pcx","mintro.pcx","pc1.pcx","pc2.pcx","pc3.pcx","tile.pcx","title.pcx"};
	
	_setvideomode(0x13);
	
	PCX_Init((pcx_picture_ptr)&intro);      
	PCX_Load("intro.pcx", (pcx_picture_ptr)&intro,1);
	PCX_Show_Buffer((pcx_picture_ptr)&intro);
	PCX_Delete((pcx_picture_ptr)&intro);
	while(!kbhit()){}
	_getch();
	
	PCX_Init((pcx_picture_ptr)&back);      
	PCX_Load("back.pcx", (pcx_picture_ptr)&back,1);
	PCX_Init((pcx_picture_ptr)&stuff);      
	PCX_Load("tile.pcx", (pcx_picture_ptr)&stuff,1);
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
			
	a=setjmp(nextlev);
	
	last=fopen("boxes.dat","rb");
	if(!last){
	 fclose(last);
	 last=fopen("boxes.dat","wb"); putc(1,last);
	 fclose(last); last=fopen("boxes.dat","rb");
	}
	level=abs(getc(last)); 
	fclose(last);   

	PCX_Show_Buffer((pcx_picture_ptr)&back);
	
	loadlevel(level);
	
	Guy.curr_frame=2;
	while(!done)
	{
		if(kbhit())
		{
			switch(getch())
			{
				case 1: done=0; break;
				case 72:move(1);  break;
				case 77:move(2);  break;
				case 80:move(3);  break;
				case 75:move(4);  break;
			    case 'r':{
			    	for (index=1; index<20; index++){
						for(nest=1; nest<6000; nest++){
							x=rand()%(index<<4)+160-(index<<3);
							y=rand()%(index*10)+100-(index*5);
							Write_Pixel(x,y,back.buffer[(y<<8)+(y<<6)+x]);
						}
					}
    				PCX_Show_Buffer((pcx_picture_ptr)&back);
    				Delay(5);
			    	longjmp(nextlev,0);
			    }break;
			    case 27:done=1; break;
			    default :break;
			}// end switch
			if(boxnum<=0){
				FScreen();
				last=fopen("boxes.dat","wb"); putc(level+1,last);
	 			fclose(last);
	 			for (index=1; index<20; index++){
					for(nest=1; nest<6000; nest++){
						x=rand()%(index<<4)+160-(index<<3);
						y=rand()%(index*10)+100-(index*5);
						Write_Pixel(x,y,back.buffer[(y<<8)+(y<<6)+x]);
					}
				}
    			PCX_Show_Buffer((pcx_picture_ptr)&back);
    			Delay(5);
	 			longjmp(nextlev,0);
	 		}
		}// end if(kbhit())
	}
	for (index=1; index<20; index++){
		for(nest=1; nest<6000; nest++){
			x=rand()%(index<<4)+160-(index<<3);
			y=rand()%(index*10)+100-(index*5);
			Write_Pixel(x,y,back.buffer[(y<<8)+(y<<6)+x]);
		}
	}	
	PCX_Delete((pcx_picture_ptr)&stuff);	
	PCX_Show_Buffer((pcx_picture_ptr)&back);
    Delay(10);
	PCX_Delete((pcx_picture_ptr)&back);
	Sprite_Delete((sprite_ptr)&Guy);
	Sprite_Delete((sprite_ptr)&Block);
	Sprite_Delete((sprite_ptr)&Hole);
	Sprite_Delete((sprite_ptr)&Wall);
	Sprite_Delete((sprite_ptr)&Floor);
	Sprite_Delete((sprite_ptr)&Fill);
	_setvideomode(_DEFAULTMODE);
}				