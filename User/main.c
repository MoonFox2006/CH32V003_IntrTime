//#define NO_HPE
//#define USE_VTF

#include "debug.h"

#define OUTPUT_RCC          RCC_APB2Periph_GPIOD
#define OUTPUT_GPIO         GPIOD
#define OUTPUT_PIN          4
#define OUTPUT_PORTSOURCE   GPIO_PortSourceGPIOD

void INTERRUPT EXTI7_0_IRQHandler(void);

static void Init_Output(void) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | OUTPUT_RCC, ENABLE);

    {
        GPIO_InitTypeDef GPIO_InitStructure = { 0 };

        GPIO_InitStructure.GPIO_Pin = 1 << OUTPUT_PIN;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
        GPIO_Init(OUTPUT_GPIO, &GPIO_InitStructure);
    }

    {
        EXTI_InitTypeDef EXTI_InitStructure = { 0 };

        GPIO_EXTILineConfig(OUTPUT_PORTSOURCE, OUTPUT_PIN);
        EXTI_InitStructure.EXTI_Line = 1 << OUTPUT_PIN;
        EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
        EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
        EXTI_InitStructure.EXTI_LineCmd = ENABLE;
        EXTI_Init(&EXTI_InitStructure);
    }

#ifdef USE_VTF
    NVIC_SetPriority(EXTI7_0_IRQn, 1 << 6);
    SetVTFIRQ((uint32_t)EXTI7_0_IRQHandler, EXTI7_0_IRQn, 0, ENABLE);
    NVIC_EnableIRQ(EXTI7_0_IRQn);
#else
    {
        NVIC_InitTypeDef NVIC_InitStructure = { 0 };

        NVIC_InitStructure.NVIC_IRQChannel = EXTI7_0_IRQn;
        NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
        NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
        NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
        NVIC_Init(&NVIC_InitStructure);
    }
#endif
}

int main(void) {
#ifdef NO_HPE
    asm volatile ("li t0, 0x02\n"
        "csrw 0x804, t0\n"); // INTSYSCR = INESTEN
#endif

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    Delay_Init();
#if (SDI_PRINT == SDI_PR_OPEN)
    SDI_Printf_Enable();
#else
    USART_Printf_Init(115200);
#endif

    printf("FCPU %lu Hz, with%s HPE and with%s VTF\r\n", SystemCoreClock,
#ifdef NO_HPE
        "out",
#else
        "",
#endif
#ifdef USE_VTF
        ""
#else
        "out"
#endif
    );

    Init_Output();

    while(1) {
        GPIO_SetBits(OUTPUT_GPIO, 1 << OUTPUT_PIN);
//        Delay_Ms(500);
    }
}

void EXTI7_0_IRQHandler(void) {
    OUTPUT_GPIO->BCR = 1 << OUTPUT_PIN; // GPIO_ResetBits(OUTPUT_GPIO, 1 << OUTPUT_PIN);
    EXTI->INTFR = 1 << OUTPUT_PIN; // EXTI_ClearITPendingBit(1 << OUTPUT_PIN);
}
