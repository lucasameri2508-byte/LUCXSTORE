#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <ppu-types.h>
#include <sys/process.h>
#include <io/pad.h>
#include <rsx/rsx.h>
#include <sysutil/sysutil.h>
#include "rsxutil.h"
SYS_PROCESS_PARAM(1001,0x100000);
static int running=1,selected=0,opened=0;
static const char *categories[]={"Juegos","Homebrews","Ports","Fix","Creditos"};
static const int categoryCount=5;
extern "C" {
static void exit_callback(){if(context){gcmSetWaitFlip(context);rsxFinish(context,1);}}
static void sysutil_callback(u64 status,u64 param,void *usrdata){(void)param;(void)usrdata;if(status==SYSUTIL_EXIT_GAME)running=0;}
}
static void setup_draw(){
 rsxSetColorMask(context,GCM_COLOR_MASK_B|GCM_COLOR_MASK_G|GCM_COLOR_MASK_R|GCM_COLOR_MASK_A);
 rsxSetColorMaskMrt(context,0);
 u16 x=0,y=0,w=(u16)display_width,h=(u16)display_height;
 f32 min=0.0f,max=1.0f,scale[4]={w*.5f,h*-.5f,(max-min)*.5f,0.0f},offset[4]={x+w*.5f,y+h*.5f,(max+min)*.5f,0.0f};
 rsxSetViewport(context,x,y,w,h,min,max,scale,offset);rsxSetScissor(context,x,y,w,h);
 rsxSetDepthTestEnable(context,GCM_FALSE);rsxSetDepthWriteEnable(context,0);
}
static void line(int x,int y,const char *s,float r,float g,float b){DebugFont::setPosition(x,y);DebugFont::setColor(r,g,b,1.0f);DebugFont::print(s);}
static void render(){
 rsxSetClearColor(context,0x10172BFF);rsxSetClearDepthStencil(context,0xffffff00);
 rsxClearSurface(context,GCM_CLEAR_R|GCM_CLEAR_G|GCM_CLEAR_B|GCM_CLEAR_A|GCM_CLEAR_S|GCM_CLEAR_Z);
 line(72,48,"LUCXSTORE",.55f,.72f,1.0f);
 line(72,76,"PLAYSTATION 3 HOMEBREW CATALOG",.72f,.78f,.91f);
 line(72,112,"------------------------------------------------",.28f,.39f,.59f);
 if(opened){line(92,160,categories[selected],.55f,.82f,1.0f);line(92,198,"CATALOG VIEW - NEXT DEVELOPMENT MILESTONE",1.0f,.78f,.38f);line(92,230,"Native XML and artwork viewer are not connected yet.",.82f,.85f,.92f);line(92,270,"Press CIRCLE to return.",.55f,.72f,1.0f);}
 else{line(92,142,"CATEGORIES",.55f,.82f,1.0f);for(int i=0;i<categoryCount;i++){char row[80];snprintf(row,sizeof(row),"%s %s",i==selected?">":" ",categories[i]);line(112,184+i*34,row,i==selected?.45f:.78f,i==selected?.85f:.82f,i==selected?1.0f:.90f);}line(92,390,"UP / DOWN SELECT     CROSS OPEN",.64f,.72f,.86f);}
 line(72,(int)display_height-72,"LUCXSTORE ALPHA 0.1 | HEN / CFW | HOMEBREW PROJECT",.42f,.52f,.70f);flip();
}
int main(int argc,const char *argv[]){
 (void)argc;(void)argv;void *host=memalign(HOST_ADDR_ALIGNMENT,HOSTBUFFER_SIZE);if(!host)return 1;
 init_screen(host,HOSTBUFFER_SIZE);ioPadInit(7);DebugFont::init();DebugFont::setScreenRes(display_width,display_height);
 sysUtilRegisterCallback(0,sysutil_callback,NULL);atexit(exit_callback);setup_draw();setRenderTarget(curr_fb);
 u8 up=0,down=0,cross=0,circle=0;
 while(running){sysUtilCheckCallback();padInfo info;memset(&info,0,sizeof(info));ioPadGetInfo(&info);if(info.status[0]){padData pad;memset(&pad,0,sizeof(pad));ioPadGetData(0,&pad);
 if(!opened){if(pad.BTN_UP&&!up)selected=(selected+categoryCount-1)%categoryCount;if(pad.BTN_DOWN&&!down)selected=(selected+1)%categoryCount;if(pad.BTN_CROSS&&!cross)opened=1;}else if(pad.BTN_CIRCLE&&!circle)opened=0;
 up=pad.BTN_UP;down=pad.BTN_DOWN;cross=pad.BTN_CROSS;circle=pad.BTN_CIRCLE;}render();}
 DebugFont::shutdown();exit_callback();return 0;
}