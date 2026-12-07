#include "Main.h"
#include "SonarDiag.h"
#include "SonarDiagConfig.h"

uint32_t key_mode;

int main(void)
{
    ErrorStatus clock_status;

    WDG_SetWatchDog(0x80007fff);
    clock_status = SystemClock();
    GPIOInit();
    UartInit(115200, 2400);
    printf("SONAR27_BOOT\r\n");
    SonarDiag_Init(clock_status);
    EXTI_EnableInt();
    while (1)
    {
        SonarDiag_Task();
        CLOCK_DelayMs(DIAG_POLL_MS);
        WDG_DogFeed();
    }
}
