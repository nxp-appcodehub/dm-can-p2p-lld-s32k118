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

#ifndef CAN_APP_H
#define CAN_APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "Std_Types.h"
#include "Port_Ci_Port_Ip.h"

/* Message buffer indexes (FlexCAN IP LLD) */
#define CAN_APP_RX_MB_IDX   (0U)
#define CAN_APP_TX_MB_IDX   (1U)

/* Set to TRUE by the RX callback when a new frame arrives; cleared by the application */
extern volatile boolean App_bNewRxFrame;

/* Last received frame content - valid when App_bNewRxFrame == TRUE */
extern uint8  App_RxData[8U];
extern uint8  App_RxLength;
extern uint32 App_RxCanId;

/* Print a null-terminated string over UART (blocking) */
void CAN_App_UartPrint(const char *msg);

/* Initialize FlexCAN driver (LLD), configure Rx MB and start the controller. */
void CAN_App_Init(void);

/* Send a classic CAN frame (standard ID). TRUE if confirmed, FALSE on timeout. */
boolean CAN_App_Send(uint32 canId, const uint8 *data, uint8 length);

#ifdef __cplusplus
}
#endif

#endif /* CAN_APP_H */
