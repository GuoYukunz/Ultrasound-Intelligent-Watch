#include "msp430x54x.h"


//RS485初始化
void initRS485(void)
{
  //RS485串口2400,N,8,1
  UCA0CTL1 |= UCSWRST;                                          // 复位串口功能
  
  UCA0CTL0 |= UCPEN;                                         // 使能奇偶效验  
  UCA0CTL0 |= UCPAR;                                         // 偶效验 
  UCA0CTL0 &= ~UCMSB;                                         // LSB first,字节的低位先传
  UCA0CTL0 &= ~UC7BIT;                                         // 8位数据模式
  UCA0CTL0 &= ~UCSPB;                                         // 1位停止位
  UCA0CTL0 &= ~UCMODE1;                                         // 选择串口功能,点对点异步通讯 
  UCA0CTL0 &= ~UCMODE0;                                         
  UCA0CTL0 &= ~UCSYNC; 
  
  UCA0CTL1 &= ~UCSSEL1;                                        // 时钟源选择ACLK
  UCA0CTL1 |= UCSSEL0;
  UCA0CTL1 &= ~UCRXEIE;                                        // 接收的字节error，接收缓冲器不接收，不产生接收中断
  UCA0CTL1 &= ~UCBRKIE;                                        // 接收的字节break，接收缓冲器不接收，不产生接收中断
  UCA0CTL1 &= ~UCDORM;                                        // not dormant
  UCA0CTL1 &= ~UCTXADDR;                                        // next frame transmitted is Data not an Address
  UCA0CTL1 &= ~UCTXBRK;                                        // next frame transmitted is not a break
  
  UCA0BR0 = 0x00;                                                 // 11.0592Mhz/0x1200=2400
  UCA0BR1 = 0x12;
  UCA0MCTL = 0;                                               // 波特率调整因子
  
  UCA0CTL1 &= ~UCSWRST;                                        // 使能串口功能
  UCA0IFG &= ~UCRXIFG;                             // 清除接收和发送中断标志
  //UCA0IE |= UCRXIE+UCTXIE;                                     // 使能接收/发送中断
} 

//RS485接收数据
/*char OnReadRS485()
{
  unsigned char ch = UCA0RXBUF;
  if(g_nGsmDataLen > 511)//超长
  {
    g_nGsmDataLen = 0;
    return 0;
  }
  if(ch == 0x0a)
    return 0;
  if(ch == 0x0d)
  {
    g_szGsmBuffer[g_nGsmDataLen] = 0;
    if(g_nGsmDataLen>=1)
    {
      g_trigger |= TRI_DECODE_GSM;
      g_nGsmDataLen = 0;
      return 1;
    }
    g_nGsmDataLen = 0;
    return 0;
  }
  g_szGsmBuffer[g_nGsmDataLen ++] = ch;
  return 0;
}

//GSM发送数据
void OnWriteGSM()
{
  UCA0IFG &= ~UCTXIFG;   // 清除发送完成中断
  if(g_pAtPtr)
  {
    if(*g_pAtPtr)
      UCA1TXBUF = *g_pAtPtr++;
    else
      g_pAtPtr = 0;
  }
}*/

void UCA0_RXD(void)
{
  UCA0IFG &= ~UCRXIFG;//清除中断标志
  unsigned char ch = UCA0RXBUF;
  UCA0TXBUF = ch; 
}

void UCA0_TXD(void)
{
  UCA0IFG &= ~UCTXIFG;//清除中断标志
  //UCA0TXBUF = 0x30;
}

//RS485
#pragma vector=USCI_A0_VECTOR
__interrupt void USCI_A0_ISR(void)
{
  //if(UCA0IFG & UCRXIFG) 
     //UCA0_RXD();
  //if(UCA0IFG & UCTXIFG)
     //UCA0_TXD();
  //LPM0;
}