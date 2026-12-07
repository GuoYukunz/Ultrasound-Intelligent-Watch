#ifndef __LCD_H
#define __LCD_H


#define LCD_CS1         P4OUT |= BIT3                   //LCD_CS置高电平 
#define LCD_CS0         P4OUT &= ~BIT3                  //LCD_CS置低电平
#define LCD_RST1        P4OUT |= BIT5                   //LCD_RST置高电平 
#define LCD_RST0        P4OUT &= ~BIT5                 //LCD_RST置低电平
#define LCD_A01         P4OUT |= BIT4                   //LCD_A0置高电平 
#define LCD_A00         P4OUT &= ~BIT4                  //LCD_A0置低电平
#define LCD_SCL1        P4OUT |= BIT0                   //LCD_SCL置高电平 
#define LCD_SCL0        P4OUT &= ~BIT0                  //LCD_SCL置低电平
#define LCD_SDA1        P4OUT |= BIT2                   //LCD_SDA置高电平 
#define LCD_SDA0        P4OUT &= ~BIT2                  //LCD_SDA置低电平


//#define LCD_BackLight11  P3OUT |= BIT7                   //LCD_BackLight置高电平 
//#define LCD_BackLight10  P3OUT &= ~BIT7                  //LCD_BackLight置低电平
//#define LCD_Power1      P4OUT |= BIT0                   //LCD_Power置高电平 
//#define LCD_Power0      P4OUT &= ~BIT0                  //LCD_Power置低电平


void InitLCD(void);
void OpenLCD(void);
void CloseLCD(void);
void ClearLCD(unsigned char xx) ;
void Display_Battery_Icon(unsigned char battery_capacity);
void Display_Magnetic_Icon(unsigned char flag);
void Display_CumChinese_Icon(void);
void Display_Date_Icon(unsigned char year, unsigned char month, unsigned char day, unsigned char hour, unsigned char minute);
void Display_Else_Icon(unsigned char flag, unsigned long dat);
void Display_up_Icon(unsigned char flag);
void Display_down_Icon(unsigned char flag);
void Display_Cum_Icon(unsigned long cum);
void LCD_ReFlash(void);

#endif 