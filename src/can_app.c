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

#ifdef __cplusplus
extern "C" {
#endif

#include "can_app.h"
#include "FlexCAN_Ip.h"
#include "Gpio_Dio_Ip.h"
#include "Lpuart_Uart_Ip.h"
#include <stdio.h>
#include <string.h>

#define CAN_APP_UART_INST    (1U)        /* LPUART_1 */
#define CAN_APP_UART_TIMEOUT (10000U)    /* us */
#define CAN_APP_TX_TIMEOUT   (1000U)

#define LED_ON   (STD_HIGH)
#define LED_OFF  (STD_LOW)

static volatile boolean s_bTxDone = FALSE;
static uint8 s_u8TxCount = 0U;
static uint8 s_u8RxCount = 0U;

volatile boolean App_bNewRxFrame = FALSE;
uint8            App_RxData[8U]  = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
uint8            App_RxLength    = 0U;
uint32           App_RxCanId     = 0U;

static Flexcan_Ip_MsgBuffType s_RxBuffer;

static Flexcan_Ip_DataInfoType s_RxInfo = {
    .msg_id_type = FLEXCAN_MSG_ID_STD,
    .data_length = 8U,
    .is_polling  = FALSE,
    .is_remote   = FALSE
};

static Flexcan_Ip_DataInfoType s_TxInfo = {
    .msg_id_type = FLEXCAN_MSG_ID_STD,
    .data_length = 8U,
    .is_polling  = TRUE,
    .is_remote   = FALSE
};

void CAN_App_UartPrint(const char *msg)
{
    uint32 len = (uint32)strlen(msg);
    if (len > 0U)
    {
        (void)Lpuart_Uart_Ip_SyncSend(CAN_APP_UART_INST, (const uint8 *)msg, len,
                                      CAN_APP_UART_TIMEOUT);
    }
}

static void Uart_PrintPayload(const uint8 *data, uint8 length)
{
    static const char hex[] = "0123456789ABCDEF";
    char  lineBuf[32U];
    uint8 pos = 0U;
    uint8 i;

    for (i = 0U; (i < length) && (i < 8U); i++)
    {
        lineBuf[pos++] = hex[(data[i] >> 4U) & 0x0FU];
        lineBuf[pos++] = hex[data[i] & 0x0FU];
        lineBuf[pos++] = ' ';
    }
    lineBuf[pos++] = '\r';
    lineBuf[pos++] = '\n';
    lineBuf[pos]   = '\0';
    CAN_App_UartPrint(lineBuf);
}

/* LLD event callback - replaces CanIf_RxIndication / TxConfirmation / BusOff */
void FlexCAN_UserCallback(uint8 instance,
                          Flexcan_Ip_EventType eventType,
                          uint32 buffIdx,
                          const struct FlexCANState *driverState)
{
    uint8 i;
    char  idBuf[40U];

    (void)instance;
    (void)buffIdx;
    (void)driverState;

    if (FLEXCAN_EVENT_RX_COMPLETE == eventType)
    {
        App_RxCanId  = (uint32)(s_RxBuffer.msgId & 0x1FFFFFFFU);
        App_RxLength = (uint8)((s_RxBuffer.dataLen > 8U) ? 8U : s_RxBuffer.dataLen);
        for (i = 0U; i < App_RxLength; i++)
        {
            App_RxData[i] = s_RxBuffer.data[i];
        }
        App_bNewRxFrame = TRUE;
        s_u8RxCount++;

        Gpio_Dio_Ip_WritePin(GREEN_PORT, GREEN_PIN, LED_ON);

        snprintf(idBuf, sizeof(idBuf), "[CAN RX] ID=0x%03X len=%u data: ",
                 (unsigned int)App_RxCanId, (unsigned int)App_RxLength);
        CAN_App_UartPrint(idBuf);
        Uart_PrintPayload(App_RxData, App_RxLength);

        /* Re-arm reception */
        (void)FlexCAN_Ip_Receive(INST_FLEXCAN_0, CAN_APP_RX_MB_IDX, &s_RxBuffer, FALSE);
    }
    else if (FLEXCAN_EVENT_TX_COMPLETE == eventType)
    {
        s_bTxDone = TRUE;
        s_u8TxCount++;
        Gpio_Dio_Ip_WritePin(BLUE_PORT, BLUE_PIN, LED_OFF);
        CAN_App_UartPrint("[CAN TX] OK - frame confirmed\r\n");
    }
    else
    {
        /* other events ignored */
    }
}

/* LLD error callback - replaces CanIf_ControllerBusOff */
void FlexCAN_ErrorCallback(uint8 instance,
                           Flexcan_Ip_EventType eventType,
                           uint32 u32ErrStatus,
                           const struct FlexCANState *driverState)
{
    (void)instance;
    (void)u32ErrStatus;
    (void)driverState;

    if (FLEXCAN_EVENT_BUSOFF == eventType)
    {
        Gpio_Dio_Ip_WritePin(RED_PORT, RED_PIN, LED_ON);
        CAN_App_UartPrint("[CAN ERR] Bus-Off detected on controller\r\n");
    }
}

void CAN_App_Init(void)
{
    (void)FlexCAN_Ip_Init(INST_FLEXCAN_0, &FlexCAN_State0, &FlexCAN_Config0);

    /* Accept all IDs on the Rx MB (mask = 0), same behaviour as MCAL HW filter code=0/mask=0 */
    (void)FlexCAN_Ip_SetRxMaskType(INST_FLEXCAN_0, FLEXCAN_RX_MASK_INDIVIDUAL);
    (void)FlexCAN_Ip_SetRxIndividualMask(INST_FLEXCAN_0, CAN_APP_RX_MB_IDX, 0x0U);

    (void)FlexCAN_Ip_SetStartMode(INST_FLEXCAN_0);

    (void)FlexCAN_Ip_ConfigRxMb(INST_FLEXCAN_0, CAN_APP_RX_MB_IDX, &s_RxInfo, 0x0U);
    (void)FlexCAN_Ip_Receive(INST_FLEXCAN_0, CAN_APP_RX_MB_IDX, &s_RxBuffer, FALSE);

    CAN_App_UartPrint("[INIT] CAN initialized and started\r\n");
}

boolean CAN_App_Send(uint32 canId, const uint8 *data, uint8 length)
{
    uint32  timeout;
    boolean result;
    char    msgBuf[64U];

    snprintf(msgBuf, sizeof(msgBuf), "[CAN TX] Sending ID=0x%03X len=%u ...\r\n",
             (unsigned int)canId, (unsigned int)length);
    CAN_App_UartPrint(msgBuf);

    Gpio_Dio_Ip_WritePin(BLUE_PORT, BLUE_PIN, LED_ON);
    s_bTxDone = FALSE;
    s_TxInfo.data_length = length;

    (void)FlexCAN_Ip_Send(INST_FLEXCAN_0, CAN_APP_TX_MB_IDX, &s_TxInfo, canId, data);

    timeout = CAN_APP_TX_TIMEOUT;
    while ((s_bTxDone == FALSE) && (timeout != 0U))
    {
        FlexCAN_Ip_MainFunctionWrite(INST_FLEXCAN_0, CAN_APP_TX_MB_IDX);
        timeout--;
    }

    if (s_bTxDone == TRUE)
    {
        result = TRUE;
    }

    else
    {
        Gpio_Dio_Ip_WritePin(BLUE_PORT, BLUE_PIN, LED_OFF);
        Gpio_Dio_Ip_WritePin(RED_PORT,  RED_PIN,  LED_ON);
        CAN_App_UartPrint("[CAN TX] TIMEOUT - no confirmation received\r\n");
        result = FALSE;
    }
    return result;
}

#ifdef __cplusplus
}
#endif
