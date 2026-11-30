#include "sdk_project_config.h"
#include "S32K144.h"
#include <stdint.h>
#include <stdbool.h>

#define TX_MAILBOX (1UL)
#define TX_MSG_ID  (1UL)

void delay_us(volatile uint32_t us)
{
    while(us--);
}

void delay_ms(volatile uint32_t ms)
{
    while(ms--)
        delay_us(4000);
}

void send_can_command(uint8_t command)
{
    can_buff_config_t buffCfg =
    {
        .enableFD = true,
        .enableBRS = true,
        .fdPadding = 0U,
        .idType = CAN_MSG_ID_STD,
        .isRemote = false
    };

    CAN_ConfigTxBuff(&can_pal1_instance,
                     TX_MAILBOX,
                     &buffCfg);

    can_message_t message =
    {
        .cs = 0U,
        .id = TX_MSG_ID,
        .data[0] = command,
        .length = 1U
    };

    CAN_Send(&can_pal1_instance,
             TX_MAILBOX,
             &message);

    while(CAN_GetTransferStatus(&can_pal1_instance,
                                TX_MAILBOX) == STATUS_BUSY);
}

int main(void)
{
    CLOCK_DRV_Init(&clockMan1_InitConfig0);

    PINS_DRV_Init(NUM_OF_CONFIGURED_PINS0,
                  g_pin_mux_InitConfigArr0);

    CAN_Init(&can_pal1_instance,
             &can_pal1_Config0);

    PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;
    PCC->PCCn[PCC_PORTC_INDEX] |= PCC_PCCn_CGC_MASK;

    /* Ultrasonic */
    PORTD->PCR[2] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1<<2);

    PORTD->PCR[3] = PORT_PCR_MUX(1);
    PTD->PDDR &= ~(1<<3);

    /* RGB */
    PORTD->PCR[15] = PORT_PCR_MUX(1); // RED
    PORTD->PCR[16] = PORT_PCR_MUX(1); // GREEN

    PTD->PDDR |= (1<<15) | (1<<16);

    /* SW1 */
    PORTC->PCR[12] = PORT_PCR_MUX(1) |
                     PORT_PCR_PE_MASK |
                     PORT_PCR_PS_MASK;

    PTC->PDDR &= ~(1<<12);

    /* SW2 */
    PORTC->PCR[13] = PORT_PCR_MUX(1) |
                     PORT_PCR_PE_MASK |
                     PORT_PCR_PS_MASK;

    PTC->PDDR &= ~(1<<13);

    uint32_t time = 0;
    uint32_t distance = 0;

    uint8_t cruise_on = 0;
    uint8_t speed_mode = 0;

    uint8_t last_sw1 = 0;
    uint8_t last_sw2 = 0;

    while(1)
    {
        uint8_t sw1_pressed =
            ((PTC->PDIR & (1<<12)) == 0);

        uint8_t sw2_pressed =
            ((PTC->PDIR & (1<<13)) == 0);

        /* Speed selection only in manual mode */
        if(cruise_on == 0)
        {
            if(last_sw1 == 0 && sw1_pressed == 1)
            {
                speed_mode = !speed_mode;
                delay_ms(200);
            }
        }

        last_sw1 = sw1_pressed;

        /* Cruise toggle */
        if(last_sw2 == 0 && sw2_pressed == 1)
        {
            cruise_on = !cruise_on;
            delay_ms(200);
        }

        last_sw2 = sw2_pressed;

        if(cruise_on)
        {
            /* Trigger ultrasonic */
            PTD->PCOR |= (1<<2);
            delay_us(2);

            PTD->PSOR |= (1<<2);
            delay_us(10);

            PTD->PCOR |= (1<<2);

            time = 0;

            while(!(PTD->PDIR & (1<<3)) &&
                  time < 30000)
            {
                time++;
            }

            time = 0;

            while((PTD->PDIR & (1<<3)) &&
                  time < 30000)
            {
                time++;
            }

            distance = time / 58;

            /* Turn off LEDs */
            PTD->PSOR |= (1<<15);
            PTD->PSOR |= (1<<16);

            if(distance < 20)
            {
                /* RED + STOP */
                PTD->PCOR |= (1<<15);

                send_can_command(0);
            }
            else
            {
                /* GREEN */
                PTD->PCOR |= (1<<16);

                if(speed_mode == 0)
                {
                    send_can_command(1); // slow
                }
                else
                {
                    send_can_command(2); // fast
                }
            }
        }
        else
        {
            /* Manual mode */

            if(sw1_pressed)
            {
                if(speed_mode == 0)
                {
                    send_can_command(1);
                }
                else
                {
                    send_can_command(2);
                }
            }
            else
            {
                send_can_command(0);
            }
        }

        delay_ms(50);
    }
}
