#include "msp430x54x.h"
#include "TDC-GP22.h"
#include "params.h"
#include "functions.h"
#include "stdio.h"
#include "TimerA0.h"
#include "UCS.h" 
#include "LCD.h"


//计量循环
void MeterLoop()
{
   readIDbytesTDCGP21();// = testcomunication();
   
   calibrateResonator();
   
   ultrasonicWaterMeterParamInit();//初始化超声波水表计量参数
   
   for(unsigned  long i= 600;i>0;i--);       // 延迟    
     
   while(1)
   {  
       ultrasonicTimeOfFlightMeasure();
   }
}

//main函数入口
int main( void )
{
  WDTCTL = WDTPW + WDTHOLD;  // 关闭看门狗 
  initUCS();  //初始化UCS
  InitLCD();
  initSPI();
  initConfigureRegisterTDCGP21(); // 初始化TDC-GP22  
  
  LCD_ReFlash();
   
  MeterLoop();
}








