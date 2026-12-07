#include "msp430x54x.h"
#include "tdc-gp22.h"
#include "params.h"
#include "functions.h"
#include "stdio.h"
#include "timerA0.h"
#include "string.h"
#include "lcd.h"


//SPI初始化
void initSPI(void)
{
    //SPI-TD_GP21，SPI通信设置
  P9SEL |= BIT1 + BIT2 + BIT3;     //SPI引脚启用,作为片内外设的对外接口
  P9DIR |= BIT1 + BIT3;           //MO,CLK设为输出 
  P9DIR &= ~BIT2;                 //MI为输入
  P9DIR |= BIT4;                  //设为输出，作TDC_SSN用
  
  P2IES |= BIT1;  
  P2IE |= BIT1;
  P2DIR &= ~BIT1;                //设为输入，作TDC_INT用
  
  P9DIR |= BIT0;                //设为输出，作TDC_RSTN用
  P9DIR |= BIT5;                //设为输出，作TDC_Fire_IN用
  P9DIR |= BIT6;                 //设为输出，作TDC_EN_Start用
  P9DIR |= BIT7;                 //设为输出，作TDC_Start用
  P8DIR |= BIT6;                 //设为输出，作TDC_EN_Stop1用
  P8DIR |= BIT7;                //设为输出，作TDC_EN_Stop2用
  
  P8DIR |= BIT4;                 //设为输出，作Channel_Switch1用
  P8DIR |= BIT5;                 //设为输出，作Channel_Switch2用
  
  
  //TDC-GP21的SPI接口
  UCB2CTL1 |= UCSWRST;             // 复位SPI功能
  UCB2CTL0 &= ~UCCKPH;
  //UCB2CTL0 |= UCCKPH;              // （TDC上面是相位1），时钟相位选择=0
  UCB2CTL0 &= ~UCCKPL;             // 时钟空闲状态下为低电平 
  UCB2CTL0 |= UCMSB;               // MSB先传,高位先发送
  UCB2CTL0 &= ~UC7BIT;             // 8位数据模式
  UCB2CTL0 |= UCMST;               // 主模式
  UCB2CTL0 &= ~UCMODE0;           // 选择模式0，三线SPI
  UCB2CTL0 &= ~UCMODE1;          
  UCB2CTL0 |= UCSYNC;              // 同步
  
  UCB2CTL1 &= ~UCSSEL_2;                                       
  UCB2CTL1 |= UCSSEL_1;            // 时钟源选择ACLK    
  
  UCB2BR0 = 0x03;                // 32768/9600=3.413
  UCB2BR1 = 0x00;
  UCA0MCTL = 0x06;               // 波特率调整因子
  
  UCB2CTL1 &= ~UCSWRST;          // 使能SPI功能,从复位模式下运行
  UCB2IFG &= ~UCRXIFG;          // 清除接收和发送中断标志
                                //接收中断标志位默认为零
  //UCB2IFG &= ~UCTXIFG;
 // UCB2IE |= UCRXIE+UCTXIE;      // 使能接收/发送中断 
  
  TDC_CS_1;
  
  TDC_Channel_Switch2_1;
  TDC_Channel_Switch1_1;
  TDC_START_1;
  TDC_EN_STOP1_1;
  TDC_EN_STOP2_1;
  TDC_EN_START_1;
  TDC_RESET_1;
} 
  
void writeByteTDCGP21(unsigned char ch)
{
  UCB2TXBUF = ch;
  while (!(UCB2IFG & UCTXIFG)); //等待上一个字节发送完成
  UCB2IFG &= ~UCTXIFG; //清发送完成标志位
}

unsigned char readByteTDCGP21(void)
{
  while(!(UCB2IFG & UCRXIFG));  //等待当前字节接收完成
  UCB2IFG &= ~UCRXIFG;    //清接收完成标志位
  return UCB2RXBUF;
}

unsigned char readAndWriteByteTDCGP21(unsigned char data)
{
  writeByteTDCGP21(data);
  return readByteTDCGP21();
}

void resetTDCGP21(void)
{
  TDC_RESET_1;
  _NOP();
  _NOP();
  _NOP();
  TDC_RESET_0;
  for(unsigned int i = 0; i < 65000; i++)
  {
    _NOP();
    _NOP();
    _NOP();
  }
  TDC_RESET_1; 
  _NOP();
  _NOP();
  _NOP();  
}

void powerOnResetTDCGP21(void)
{
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(POWER_ON_RESET);
  _NOP();
  _NOP();
  _NOP(); 
  TDC_CS_1;
}

void initMeasureTDCGP21(void)
{
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(INIT_MEASURE);
  _NOP();
  _NOP();
  _NOP(); 
  TDC_CS_1;
}

void calibrateResonatorTDCGP21(void)
{
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(START_CAL_OSC);
  _NOP();
  _NOP();
  _NOP();  
  TDC_CS_1;
}

void timeFlightStartTDCGP21(void)
{
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(START_TOF);
  _NOP();
  _NOP();
  _NOP();
  TDC_CS_1;
}

void timeFlightRestartTDCGP21(void)
{
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(START_TOF_RESTART);
  _NOP();
  _NOP();
  _NOP();
  TDC_CS_1;
}

void tempStartTDCGP21(void)
{
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(START_TEMP);
  _NOP();
  _NOP();
  _NOP();
  TDC_CS_1;
}


void configureRegisterTDCGP21(unsigned char opcode_address,unsigned long config_reg_data)
{
  unsigned char data_byte_lo;
  unsigned char data_byte_mid1;
  unsigned char data_byte_mid2;
  unsigned char data_byte_hi;
  
  data_byte_lo = config_reg_data;
  data_byte_mid1 = config_reg_data>>8;
  data_byte_mid2 = config_reg_data>>16;
  data_byte_hi = config_reg_data>>24;
  
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(opcode_address);
  readAndWriteByteTDCGP21(data_byte_hi);
  readAndWriteByteTDCGP21(data_byte_mid2);
  readAndWriteByteTDCGP21(data_byte_mid1);
  readAndWriteByteTDCGP21(data_byte_lo); 
  _NOP();
  _NOP();
  _NOP();
  TDC_CS_1;
}


unsigned int readStatusRegisterTDCGP21(void)
{
  unsigned int result = 0;
  
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(READ_STAT);
    //读第一个字节
  result |= readAndWriteByteTDCGP21(DUMMY_DATA);
  result <<= 8;
    //读第二个字节
  result |= readAndWriteByteTDCGP21(DUMMY_DATA);
  _NOP();
  _NOP();
  _NOP();
  TDC_CS_1;
  
  return result;
}

float readPW1STRegisterTDCGP22(void)
{
  float result = 0;
  unsigned char resultByte;
  
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(READ_PW1ST);
    //读第一个字节
  resultByte = readAndWriteByteTDCGP21(DUMMY_DATA);
  _NOP();
  _NOP();
  _NOP();
  TDC_CS_1;
  
  if( (resultByte & 0x80) != 0x00 )
  {
    result += 1;
  }
  resultByte = resultByte & 0x7F;
  result = result + (float)(resultByte >> 3)/16 + (float)((resultByte << 1) & 0x0F)/256; 
  
  return result;
}

unsigned long readRegisterTDCGP21(unsigned char read_opcode_address)
{
  unsigned long result_read = 0;
  
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(read_opcode_address);
  //读第一个字节
  result_read |= readAndWriteByteTDCGP21(DUMMY_DATA);
  result_read <<= 8;
  //读第二个字节
  result_read |= readAndWriteByteTDCGP21(DUMMY_DATA);
  result_read <<= 8;
  //读第三个字节
  result_read |= readAndWriteByteTDCGP21(DUMMY_DATA);
  result_read <<= 8;
  //读第四个字节
  result_read |= readAndWriteByteTDCGP21(DUMMY_DATA);
  _NOP();
  _NOP();
  _NOP();
  TDC_CS_1;
  
  return result_read;
}


unsigned char ID_Bytes[7];
//testcomunication();
void readIDbytesTDCGP21(void)
{ 
  TDC_CS_0;
  _NOP();
  _NOP();
  _NOP();
  readAndWriteByteTDCGP21(READ_IDBIT);
  //读第一个字节
  ID_Bytes[0] = readAndWriteByteTDCGP21(0xff);
  //读第二个字节
  ID_Bytes[1] = readAndWriteByteTDCGP21(0xff);
  //读第三个字节
  ID_Bytes[2] = readAndWriteByteTDCGP21(0xff);
  //读第四个字节
  ID_Bytes[3] = readAndWriteByteTDCGP21(0xff);
  //读第五个字节
  ID_Bytes[4] = readAndWriteByteTDCGP21(0xff);
  //读第六个字节
  ID_Bytes[5] = readAndWriteByteTDCGP21(0xff); 
  //读第七个字节
  ID_Bytes[6] = readAndWriteByteTDCGP21(0xff);
  _NOP();
  _NOP();
  _NOP();
  TDC_CS_1;
}

void initConfigureRegisterTDCGP21( void )
{
  resetTDCGP21();
  powerOnResetTDCGP21();
  for(unsigned int i = 0; i < 65000; i++);
  initMeasureTDCGP21();
  configureRegisterTDCGP21( WRITE_REG0, 0x43CBE800 );     /// Configure TDC register.
	// 设置低四位超声波发射的脉冲数为20个；            4M陶瓷晶振，1MHz脉冲，设置时钟信号产生脉冲分频因数为3=4分频；
	// 设置校准陶瓷晶振需要32.768KHz周期数为3=16个周期=488.28125us；                  设置高速参考时钟CLKHS分频因数为0=不分频；
	// 设置高速参考时钟CLKHS起振后和开始测量前的时间间隔为6=5.14ms;               设置温度测量端口数为1=4个温度测量端口；
	// 设置温度测量的循环时间为1=512us；              设置温度测量前的假测量次数为1=4次；
	// 设置温度测量参考时钟信号为1=128*CLSHS；             设置ALU中的校准为1=校准开启；
	// 设置TDC运行中的自动校准为0=在测量后自动校准；               设置测量范围为1=选择测量范围2（500ns~4ms）,范围2测量>2μs的时差；
	// 设置stop1,stop2,start信号为0=非反向输入信号（上升沿）；
  configureRegisterTDCGP21( WRITE_REG1, 0x21444001 );
	// 定义ALU数据处理的计算公式：（测量范围1：HIT1-HIT2）,（测量范围2：HIT2-start）
	// 设置HIT2为2=1.Stop Ch1（Stop通道1的第一个接收信号）；                    设置HIT1为1=Start（Start启动信号）；
	// 设置快速初始化功能为0=关闭该功能；                  这里有一个保留位；                    设置Stop通道2的预期脉冲数为0=关闭Stop通道2；
	// 设置设置Stop通道1的预期脉冲接收数为4=4个脉冲(实际只有3个，Start算一个)；           设置32.768KHz晶振的低功耗为0=低电流；
	// 设置fire脉冲作为触发TDC_Start信号为1=应用fire内部触发Start；          设置EN_START管脚功能为1=START_TDC信号输出；
	// 设置FIRE_IN管脚功能为7=32KHz 信号输出；
  configureRegisterTDCGP21( WRITE_REG2, 0xA0140002 );
	// 设置TimeOut(溢出)中断触发有效，EndHits(达到预定采样数)中断触发无效，ALU(ALU数据处理完成)中断触发有效，中断都开启；
	// 设置通道2的边沿敏感性为0=上升沿或则下降沿,这里仅应用上升沿；
	// 设置通道1的边沿敏感性为0=上升沿或则下降沿,这里仅应用上升沿；
	// 设置内部允许Stop1通道接收第1个信号的延迟时间为DELVAL1=160.0,第一个stop脉冲在40μs后才会被接受
	// (共19位,其中14位整数部分,5位小数部分)；
  configureRegisterTDCGP21( WRITE_REG3, 0xF8A24803 );
	// 设置在测量范围2，自动计算所有开启获得的脉冲TOF，并将结果的平均值写入结果寄存器3当中，这里为1=开启该功能；
        // 设置是否开启第一波检测功能，这里为1=开启该功能；
	// 设置由于timeout强迫ALU写入0xFFFFFFFF到结果寄存器的功能为1=开启该功能,防止读取状态寄存器的时间不够；
	// 设置测量范围2的溢出时间限制为3=4096us,在4096μs后如果没有信号则测量溢出；
	// 设置内第一波检测到后，第3个stop是接收第几个回波周期，这里为A=第一波后的第10个回波为第3个stop;
	// 设置内第一波检测到后，第2个stop是接收第几个回波周期，这里为9=第一波后的第9个回波为第2个stop;
        // 设置内第一波检测到后，第1个stop是接收第几个回波周期，这里为8=第一波后的第8个回波为第1个stop;
  configureRegisterTDCGP21( WRITE_REG4, 0x20004A04 );
	// 这里有十五个保留位；
        // 设置是否关闭脉冲宽度测量功能，这里为0=开启该功能；
        // 设置第一波识别的边沿敏感，这里为0=上升沿；
        // 设置是否开启额外的offset +20mV，这里为1=关闭该功能;
        // 设置是否开启额外的offset -20mV，这里为0=关闭该功能；
	// 设置比较器offset，单位为1mV, 这里为F=+10mV;这里总的offset为 (+10mV)+(+10mV) = +30mV;
  configureRegisterTDCGP21( WRITE_REG5, 0x40000005 );
	// 设置关闭FIRE_UP，先从FIRE_DOWN下游测量开始,交替的给上游下游换能器进行驱动测量；
	// 设置Start通道是否外加噪声为0=关闭噪声单元；                设置是否关闭相位噪声单元为0=开启相位噪声移位单元；
	// 设置用于声环法的脉冲序列的重复次数为0=不重复，无需声环法；               设置脉冲序列的相位是否需要改变为0=不改变其相位；
  configureRegisterTDCGP21( WRITE_REG6, 0xC0F06106 );
	// 设置是否开启超声波流量测量中需要的模拟测量部分为1=开启模拟部分测量；
	// 设置是否应用内部的温度测量用的施密特触发器为1=应用内部施密特触发器；                          这里有一个保留位；
        // 设置比较器offset，这里为0=0mV;
	// 设置内部模拟电路RC的电容充电时间为3=300us，即TW2 =3, 300μs 延迟来给高通电容进行充电；
	// 设置是否允许EEPROM动作结束中断为1=允许EEPROM 动作结束；
	// 设置高速参考时钟CLKHS起振后和开始测量前的时间间隔的最高位，设置值为6=5.14ms；
	// 设置一个完整的测量周期内触发第二次温度测量的时间，以50/60Hz倍数给出，为0=1.0倍；
	// 设置一个完整的测量周期内触发下游时间测量的时间，以50/60Hz倍数给出，为0=1.0倍；
	// 设置一个完整的测量周期内，两次测量之间的延迟时间是基于50Hz还是60Hz，为0=50Hz=20ms；
	// 设置fire_up和fire_down引脚在非活动状态时的电平，如果应用芯片内部的模拟部分，则必须设为1=低电平；
	// 设置测量范围2中，将测量精度提高4倍，为1=开启；
	// 设置测量范围2中，将测量精度加倍，为0=不开启，当设置了4精度模式的时候这里必须设为0；
	// 设置温度测量端口测量顺序是否反向为0=不反向，测量顺序为PT1->PT2->PT3->PT4;
	// 设置高三位超声波发射的脉冲数为20个；
}

void calibrateResonator( void )
{
  unsigned long temp;

  TDC_EN_START_1;  /// In calibrate resonator, EN_START pin must be to set 1.

  initMeasureTDCGP21();                                   /// Init TDC measure.
  calibrateResonatorTDCGP21();                            /// Calibrate resonator.

  while( 0 == g_tdcInterruptFlag );
  g_tdcInterruptFlag = 0;
  g_tdcStatusRegister = readStatusRegisterTDCGP21();
  
  temp = readRegisterTDCGP21(READ_RES0+(g_tdcStatusRegister&0x0007)-1);
  g_calibrateResult = dotHextoDotDec(temp);
  // 16*(1/32768)/0.25*1000000=1953.125
  g_calibrateCorrectionFactor = 1953.125/g_calibrateResult;
}



typedef struct {
	unsigned long 	TotalVolume; // 1L/10000
	unsigned long 	TotalVolumeDecimal;  //Decimal*10000
	float	InstantFlowRate;	//当前流速
	float	InstantFrequence;	//当前频率
	unsigned short	InstantInterval;	//
} FLOW_ST;

typedef struct {
	unsigned char m_state;
	unsigned char m_direction;			//流向预设
	unsigned long m_upper_threshold;	//上限报警值
	unsigned long m_low_threshold;		//下限报警值
	unsigned char m_pulse_volume;		//脉冲输出设置 1： 0.01；2：0.001
	unsigned long m_freq[WATERFLOW_COEFF_MAX_COUNT];
	unsigned long m_velocity[WATERFLOW_COEFF_MAX_COUNT];
	long m_freq_buchang[WATERFLOW_COEFF_MAX_COUNT];
	unsigned short m_coeff_count;
} WFM_PARAMETER ;

typedef struct {
	unsigned char		State;
	WFM_PARAMETER		Config;
	FLOW_ST				Normal;
	FLOW_ST				Reverse;

	unsigned char 		WaterFlow_Direction;	//当前流向
	unsigned char 		WaterFlow_Warn;			//报警
	unsigned short		Interval;				//timer interval by msec
	float		TotalNormalCount;
	float		TotalReverseCount;
}WFM_INFO;

typedef struct {
	float Normal_SumCnt;
	float Reverse_SumCnt;
	unsigned short NormalDuration;
	unsigned short ReverseDuration;
	float NormalCntPre;
	float ReverseCntPre;
} WFMCOUNTINFO;

 WFMCOUNTINFO WFMCountInfo;
 WFM_INFO	WfmInfo;

 
unsigned char displayFre;
void ultrasonicTimeOfFlightMeasure(void)
{
     unsigned int i;
     unsigned long temp;
     
     initMeasureTDCGP21();
     timeFlightRestartTDCGP21();
        
     while( 0 == g_tdcInterruptFlag );
     g_tdcInterruptFlag = 0;
     g_tdcStatusRegister = readStatusRegisterTDCGP21();
     // Error
     if( (g_tdcStatusRegister & 0x0600) != 0x0000 )  /// Timeout error.
     {          
       g_downTimeOutFlag = 1;  /// 空管断
     }
     else
     {     
       temp = readRegisterTDCGP21(READ_RES3);
       g_timeResult3 = dotHextoDotDec(temp);
       g_averageTimeResultDown = g_timeResult3/3;
     }
     
     initMeasureTDCGP21();
     while( 0 == g_tdcInterruptFlag );
     g_tdcInterruptFlag = 0;
     g_tdcStatusRegister = readStatusRegisterTDCGP21();
     // Error
     if( (g_tdcStatusRegister & 0x0600) != 0x0000 )  /// Timeout error.
     {          
       g_upTimeOutFlag = 1;   /// 空管断
     }
     else
     {          
       temp = readRegisterTDCGP21(READ_RES3);
       g_timeResult3 = dotHextoDotDec(temp);
       g_averageTimeResultUp = g_timeResult3/3;    
     }
     
     calibrateResonator();
     
     
     g_PW1STValue = readPW1STRegisterTDCGP22();
     
     if( (0 == g_downTimeOutFlag) && (0 == g_upTimeOutFlag) )
     {
       g_averageTimeResultDown = g_averageTimeResultDown*0.25/g_calibrateCorrectionFactor;
       g_averageTimeResultUp = g_averageTimeResultUp*0.25/g_calibrateCorrectionFactor;
       g_timeOfFlight = (long)((g_averageTimeResultDown - g_averageTimeResultUp)*1000000);     

       Display_Magnetic_Icon(0);
       
       for( i = 9; i > 0; i-- )  //将最新一次的飞行时间差采样，送入缓冲区（8 bits）
        {
          g_timeOfFlightBuffer[i] = g_timeOfFlightBuffer[i-1];
        }
        g_timeOfFlightBuffer[0] = g_timeOfFlight;

        long tempValueBuffer[10];  // 排序，求平均
        for( i = 0; i < 10; i++ )
        {
          tempValueBuffer[i] = g_timeOfFlightBuffer[i];
        }
        unsigned j, k;
        long tempValue;
        for( j = 0; j < 10-1; j++ )
        {
          for( k = 0; k < 10-j-1; k++ )
          {
            if( tempValueBuffer[k] > tempValueBuffer[k+1] )
            {
              tempValue = tempValueBuffer[k];
              tempValueBuffer[k] = tempValueBuffer[k+1];
              tempValueBuffer[k+1] = tempValue;
            }
          }
        }
        long tempValueSum = 0;
        for( i = 1; i < 9; i++ )
        {
          tempValueSum += tempValueBuffer[i];
        }
        tempValueSum = tempValueSum/8;
        g_timeOfFlight_ave = tempValueSum;
        g_tofDisplay = tempValueSum;

        if( 0 == g_valueOpenFlag ) //阀门未开启
        {
            if( tempValueSum >= TofThresholdVale )
            {
                    g_valueOpenCount++;
                    if( g_valueOpenCount >= 3 )
                    {
                            g_valueOpenFlag = 1; //阀门开启
                            Display_up_Icon(1);
                            g_valueOpenCount = 0;
                            if(WfmInfo.State== WFM_STATE_IDLE)
                            {
                                    WfmInfo.State = WFM_STATE_RUN;
                                    InitTimerA0(WfmInfo.Interval); //开启2s定时器
                            }
                    }
            }
            else
            {
                    g_valueOpenCount = 0;
            }
        }
        else
        {
          // 反射式管段，采用速度差法计算管段线平均速度公式：V = L/2*(Ttof/Tdown/Tup),L = 0.06
          // 这里线速度的单位为：mm/s
          //g_waterLineSpeed = 0.06/2*(tempValueSum/g_averageTimeResultDown/g_averageTimeResultUp)*1000;
          g_waterLineSpeed = tempValueSum/(g_averageTimeResultDown-25)/(g_averageTimeResultUp-25)*30;
          //g_waterLineSpeed = 0.0183027*tempValueSum;
          // 测试管段DN = 20mm
          // 线速度转换为面速度这里简单地处理为：面速度=线速度*3/4，在实际应用中，要用分段直线去拟合（建议参考论文：单声道超声水表测量特性分段校正方法的研究，宁波水表 ：姚灵，王让定， 左富强）
          // 瞬时流速qv = S*Lv = Kh*(3.1415926*0.02*0.02/4)*g_waterLineSpeed
          // 这里面速度的单位为：mL/s
          //g_waterSurfaceSpeed = 0.75*(3.1415926*0.02*0.02/4)*g_waterLineSpeed*1000;
          g_waterSurfaceSpeed = g_waterLineSpeed*0.235619445;
        }
        displayFre++;
        if( displayFre >= 50 )
        {
            displayFre = 0;
            //累积量整数部分
            Display_Cum_Icon(WfmInfo.Normal.TotalVolumeDecimal);   
            // 飞行时间显示
            if(g_tofDisplay<0)
              g_tofDisplay = g_tofDisplay*(-1);
            Display_Tof_Icon(g_tofDisplay);  
        }  
     }
     else
     {           
       g_downTimeOutFlag = 0;
       g_upTimeOutFlag = 0;
       Display_Magnetic_Icon(1);
       initConfigureRegisterTDCGP21();
     } 
}


void ultrasonicWaterMeterParamInit(void)
{
	memset(&WFMCountInfo,0,sizeof(WFMCOUNTINFO));

	WfmInfo.Interval	= 2;	//定时2s
	WfmInfo.State 	= WFM_STATE_IDLE;
	WfmInfo.Normal.InstantFlowRate = 0;
	WfmInfo.Normal.InstantFrequence = 0;
	WfmInfo.WaterFlow_Direction = WATERFLOW_NONE;
	WfmInfo.WaterFlow_Warn = WATERFLOW_WARN_NONE;
	WfmInfo.TotalNormalCount = 0;
	WfmInfo.TotalReverseCount = 0;

	WfmInfo.Config.m_coeff_count = 8;
	WfmInfo.Config.m_freq[0] = 5250;// 50
	WfmInfo.Config.m_freq[1] = 9800;// 100
	WfmInfo.Config.m_freq[2] = 19200;// 200
	WfmInfo.Config.m_freq[3] = 46500;// 500
	WfmInfo.Config.m_freq[4] = 90500; // 1000
	WfmInfo.Config.m_freq[5] = 178500;// 2000
	WfmInfo.Config.m_freq[6] = 356000;// 4000
	WfmInfo.Config.m_freq[7] = 450000;// 5000

	WfmInfo.Config.m_velocity[0] = 781686;//
	WfmInfo.Config.m_velocity[1] = 817495;//
	WfmInfo.Config.m_velocity[2] = 852054;//
	WfmInfo.Config.m_velocity[3] = 882328;//
	WfmInfo.Config.m_velocity[4] = 885863; //
	WfmInfo.Config.m_velocity[5] = 901360;//
	WfmInfo.Config.m_velocity[6] = 917787;//
	WfmInfo.Config.m_velocity[7] = 922145;//

}


/***************************************************************************
	AmrTimerIntProcess

	description	: Amr timer interrupt Process
	argument	:
	return: 	:
***************************************************************************/
void AmrTimerIntProcess(void)
{
	float countgapN=0, countgapR=0;
	static unsigned char NormalExpired;

	// Normal
	if( g_waterSurfaceSpeed >= 0 )
	{
		countgapN = g_waterSurfaceSpeed*WfmInfo.Interval;
	}
	WfmInfo.TotalNormalCount += countgapN;
	WFMCountInfo.Normal_SumCnt	+= countgapN;

	if (countgapN != 0)
	{
		NormalExpired = 0;
	}
	WFMCountInfo.NormalDuration++;

	//Reverse
	if( g_waterSurfaceSpeed < 0 )
	{
		countgapR = (-1)*g_waterSurfaceSpeed*WfmInfo.Interval;
	}
	WfmInfo.TotalReverseCount += countgapR;
	WFMCountInfo.Reverse_SumCnt	+= countgapR;

	if ( WFMCountInfo.Normal_SumCnt >= AMRC_COUNTTHRESHOLD )
	{	//calculate freq
		if(WFMCountInfo.Normal_SumCnt >= WFMCountInfo.Reverse_SumCnt)
		{
			WFMCountInfo.Normal_SumCnt -= WFMCountInfo.Reverse_SumCnt;

			WfmInfo.WaterFlow_Direction = WATERFLOW_NORMAL;
			WfmInfo.Normal.InstantInterval = WFMCountInfo.NormalDuration;
			WfmInfo.Normal.InstantFrequence = WFMCountInfo.Normal_SumCnt;

			//calculate volume
			if( g_timeOfFlight_ave < 0 )
			{
				g_timeOfFlight_ave = (-1)*g_timeOfFlight_ave;
			}
			CalcVolume(WfmInfo.Normal.InstantFrequence,(unsigned long)g_timeOfFlight_ave);

			//Event_SetEvent(EVENT_FLOW,WfmInfo.WaterFlow_Direction,WfmInfo.WaterFlow_Warn);
		}
		// reset
		WFMCountInfo.NormalDuration = 0;
		WFMCountInfo.Normal_SumCnt = 0;
		WFMCountInfo.Reverse_SumCnt = 0;
	}
	else if (WFMCountInfo.NormalDuration >= WATERFLOW_MAXEXPIRED)
	{
		if (WFMCountInfo.Normal_SumCnt >= AMRC_COUNTTHRESHOLDCLOSE)
		{
			//calculate freq
			if(WFMCountInfo.Normal_SumCnt >= WFMCountInfo.Reverse_SumCnt)
			{
				WFMCountInfo.Normal_SumCnt -= WFMCountInfo.Reverse_SumCnt;

				WfmInfo.WaterFlow_Direction = WATERFLOW_NORMAL;
				WfmInfo.Normal.InstantFrequence = WFMCountInfo.Normal_SumCnt;
				WfmInfo.Normal.InstantInterval = WFMCountInfo.NormalDuration;

				//calculate volume
				if( g_timeOfFlight_ave < 0 )
				{
					g_timeOfFlight_ave = (-1)*g_timeOfFlight_ave;
				}
				CalcVolume(WfmInfo.Normal.InstantFrequence,(unsigned long)g_timeOfFlight_ave);

				//Event_SetEvent(EVENT_FLOW,WfmInfo.WaterFlow_Direction,WfmInfo.WaterFlow_Warn);
			}
		}
		else
		{
			//calculate freq
			if(WFMCountInfo.Normal_SumCnt >= WFMCountInfo.Reverse_SumCnt)
			{
				WFMCountInfo.Normal_SumCnt -= WFMCountInfo.Reverse_SumCnt;

				WfmInfo.WaterFlow_Direction = WATERFLOW_NORMAL;
				WfmInfo.Normal.InstantFrequence = WFMCountInfo.Normal_SumCnt;
				WfmInfo.Normal.InstantInterval = WFMCountInfo.NormalDuration;

				//calculate volume
				if( g_timeOfFlight_ave < 0 )
				{
					g_timeOfFlight_ave = (-1)*g_timeOfFlight_ave;
				}
				CalcVolume(WfmInfo.Normal.InstantFrequence,(unsigned long)g_timeOfFlight_ave);

				//Event_SetEvent(EVENT_FLOW,WfmInfo.WaterFlow_Direction,WfmInfo.WaterFlow_Warn);
			}                  

			NormalExpired = 1;
		}
		// reset
		WFMCountInfo.NormalDuration = 0;
		WFMCountInfo.Normal_SumCnt = 0;
		WFMCountInfo.Reverse_SumCnt = 0;
	}

	if (NormalExpired)
	{
                NormalExpired = 0;
                WfmInfo.State = WFM_STATE_IDLE;
		WfmInfo.WaterFlow_Direction = WATERFLOW_NONE;
		WfmInfo.Normal.InstantFrequence = 0;
		WfmInfo.Normal.InstantInterval = 0;

		StopTimerA0();
		g_valueOpenFlag = 0; //阀门关闭
                g_waterSurfaceSpeed = 0;
                Display_up_Icon(0);
		//Event_SetEvent(EVENT_FLOW,WfmInfo.WaterFlow_Direction,WfmInfo.WaterFlow_Warn);

	}

}


void CalcVolume(float frequence,unsigned long tof_ave)
{
	int i;
	unsigned long freq;
	unsigned long coeff;
	unsigned long coeff1;
	unsigned long vol  = 0;
	unsigned long vol1 = 0;
	unsigned long f;
	unsigned long frequence1;

	/*f = tof_ave;
	for(i=0;i<WfmInfo.Config.m_coeff_count;i++)
	{
		if(f < WfmInfo.Config.m_freq[i])
		{
			break;
		}
	}

	if(i>=WfmInfo.Config.m_coeff_count)
	{
		i = WfmInfo.Config.m_coeff_count - 1;
	}
	else if(i==0)
	{
		i = 1;
	}

	freq = WfmInfo.Config.m_freq[i] - WfmInfo.Config.m_freq[i-1];
	if(freq==0){
		coeff = WfmInfo.Config.m_velocity[i];
	}
	else{
		coeff = WfmInfo.Config.m_velocity[i] - WfmInfo.Config.m_velocity[i-1];
		coeff1 = (coeff*(f-WfmInfo.Config.m_freq[i-1]))/freq + WfmInfo.Config.m_velocity[i-1];
	}

	frequence1 = (unsigned long)(frequence*coeff1/1000000UL);
        g_waterSurfaceSpeedDisp = (float)(g_waterSurfaceSpeed*coeff1/1000000UL);
         */
	// WfmInfo.Normal.TotalVolume单位是0.1m3，WfmInfo.Normal.TotalVolumeDecimal单位是1mL
	//vol = (unsigned long)frequence1+WfmInfo.Normal.TotalVolumeDecimal;
        vol = (unsigned long)frequence+WfmInfo.Normal.TotalVolumeDecimal;
	vol1 = vol/1000000UL;
	WfmInfo.Normal.TotalVolumeDecimal = vol-vol1*1000000UL;
	WfmInfo.Normal.TotalVolume += vol1;
        if(vol1>0)
        {
          //累积量整数部分
          Display_Cum_Icon(WfmInfo.Normal.TotalVolume); 
         
        }

	if(WfmInfo.Normal.TotalVolume >= MAX_TOTALVOLUME)
		WfmInfo.Normal.TotalVolume -= MAX_TOTALVOLUME;      
        
}



void DelayNS(unsigned long dly)
{
	unsigned int  i;
		for(i=0;i<dly;i++);
} 

#pragma vector=PORT2_VECTOR
__interrupt void PORT2 (void)
{
  if(P2IFG & BIT1)//TDCGP21 interrupt pin
  {
    g_tdcInterruptFlag = 1;
    P2IFG = 0;  //手动清中断标志位
    return;
  }

}



