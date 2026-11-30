#include "sdk_project_config.h"
#include "S32K144.h"
#include <stdint.h>
#include <stdbool.h>

#define RX_MAILBOX  (0UL)
#define RX_MSG_ID   (1UL)

void delay_us(volatile uint32_t us)
{
    while(us--);
}

void delay_ms(volatile uint32_t ms)
{
    while(ms--)
        delay_us(4000);
}

int main(void)
{
    CLOCK_DRV_Init(&clockMan1_InitConfig0);

    PINS_DRV_Init(NUM_OF_CONFIGURED_PINS0,
                  g_pin_mux_InitConfigArr0);

    CAN_Init(&can_pal1_instance,
             &can_pal1_Config0);

    PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;

    PORTD->PCR[4] = PORT_PCR_MUX(1);
    PORTD->PCR[5] = PORT_PCR_MUX(1);

    PTD->PDDR |= (1<<4) | (1<<5);

    can_buff_config_t buffCfg =
    {
        .enableFD = true,
        .enableBRS = true,
        .fdPadding = 0U,
        .idType = CAN_MSG_ID_STD,
        .isRemote = false
    };

    CAN_ConfigRxBuff(&can_pal1_instance,
                     RX_MAILBOX,
                     &buffCfg,
                     RX_MSG_ID);

    while(1)
    {
        can_message_t recvMsg;

        CAN_Receive(&can_pal1_instance,
                    RX_MAILBOX,
                    &recvMsg);

        while(CAN_GetTransferStatus(&can_pal1_instance,
                                    RX_MAILBOX) == STATUS_BUSY);

        uint8_t command = recvMsg.data[0];

        if(command == 0)
        {
            /* STOP */
            PTD->PCOR |= (1<<4);
            PTD->PCOR |= (1<<5);
        }
        else if(command == 1)
        {
            /* MODERATE SLOW */

            PTD->PSOR |= (1<<4);
            PTD->PCOR |= (1<<5);

            delay_ms(100);

            PTD->PCOR |= (1<<4);
            PTD->PCOR |= (1<<5);

            delay_ms(80);
        }
        else if(command == 2)
        {
            /* FULL FAST */
            PTD->PSOR |= (1<<4);
            PTD->PCOR |= (1<<5);
        }
    }
}
