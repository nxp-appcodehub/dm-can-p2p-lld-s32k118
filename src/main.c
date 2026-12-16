/*
 *   Copyright 2026 NXP
 *
 *   NXP Proprietary. This software is owned or controlled by NXP and may only be
 *   used strictly in accordance with the applicable license terms.  By expressly
 *   accepting such terms or by downloading, installing, activating and/or otherwise
 *   using the software, you are agreeing that you have read, and that you agree to
 *   comply with and are bound by, such license terms.  If you do not agree to be
 *   bound by the applicable license terms, then you may not retain, install,
 *   activate or otherwise use the software.
 *
 */

/**
 *   @file main.c
 *
 *   @addtogroup main_module main module documentation
 *   @{
 */

#ifdef __cplusplus
extern "C"{
#endif

#include "Mcal.h"
#include "Clock_Ip.h"
#include "IntCtrl_Ip.h"
#include "Port_Ci_Port_Ip.h"
#include "Gpio_Dio_Ip.h"
#include "OsIf.h"
#include "Lpuart_Uart_Ip.h"
#include "Lpuart_Uart_Ip_Sa_PBcfg.h"
#include "can_app.h"

#define LED_ON              (STD_HIGH)
#define LED_OFF             (STD_LOW)
#define TX_INTERVAL_MS      (500U)
#define RX_LED_FLASH_MS     (200U)
#define UART_INST           (1U)

/* Declares Lpuart_Uart_Ip_xHwConfigPB_1 */
LPUART_UART_IP_SA_CONFIG_PB

static void DelayMs(uint32 ms)
{
    uint32 cur = OsIf_GetCounter(OSIF_COUNTER_SYSTEM);
    uint32 elapsed = 0U;
    uint32 timeout = OsIf_MicrosToTicks(ms * 1000U, OSIF_COUNTER_SYSTEM);

    while (elapsed < timeout)
    {
        elapsed += OsIf_GetElapsed(&cur, OSIF_COUNTER_SYSTEM);
    }
}

int main(void)
{
    /* TRUE -> this board SENDS frames; FALSE -> this board RECEIVES frames */
    boolean boardSender = FALSE;
    uint8 txPayload[8U] = { 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U, 0x08U };
    uint8 txSeq = 0U;

    OsIf_Init(NULL_PTR);
    Clock_Ip_Init(&Clock_Ip_aClockConfig[0]);
    IntCtrl_Ip_Init(&IntCtrlConfig_0);

    Port_Ci_Port_Ip_Init(
        NUM_OF_CONFIGURED_PINS_PortContainer_0_BOARD_InitPeripherals,
        g_pin_mux_InitConfigArr_PortContainer_0_BOARD_InitPeripherals);

    Lpuart_Uart_Ip_Init(UART_INST, &Lpuart_Uart_Ip_xHwConfigPB_1);

    Gpio_Dio_Ip_WritePin(BLUE_PORT, BLUE_PIN, LED_OFF);
    Gpio_Dio_Ip_WritePin(GREEN_PORT, GREEN_PIN, LED_OFF);
    Gpio_Dio_Ip_WritePin(RED_PORT, RED_PIN, LED_OFF);

    CAN_App_Init();

    if (boardSender)
    {
        CAN_App_UartPrint("[INIT] Board role: SENDER\r\n");
    }
    else
    {
        CAN_App_UartPrint("[INIT] Board role: RECEIVER\r\n");
    }

    for (;;)
    {
        if (boardSender)
        {
            txPayload[0] = txSeq;
            txSeq++;

            if (CAN_App_Send(0x100U, txPayload, 8U) == FALSE)
            {
                DelayMs(100U);
                Gpio_Dio_Ip_WritePin(RED_PORT, RED_PIN, LED_OFF);
            }
            DelayMs(TX_INTERVAL_MS);
        }
        else
        {
            if (App_bNewRxFrame == TRUE)
            {
                App_bNewRxFrame = FALSE;
                DelayMs(RX_LED_FLASH_MS);
                Gpio_Dio_Ip_WritePin(GREEN_PORT, GREEN_PIN, LED_OFF);
            }
        }
    }

    return 0;
}

#ifdef __cplusplus
}
#endif
