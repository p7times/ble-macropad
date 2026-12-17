/**
  ******************************************************************************
  * @file    hids_app.c
  * @author  MCD Application Team
  * @brief   Human Interface Device Service Application
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2019-2021 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */



/* Includes ------------------------------------------------------------------*/
#include "app_common.h"

#include "dbg_trace.h"
#include "app_ble.h"
#include "ble.h"
#include "hids_app.h"
#include "stm32_seq.h"


/* Private typedef -----------------------------------------------------------*/
#if((BLE_CFG_HIDS_INPUT_REPORT_NB != 0) || (BLE_CFG_HIDS_KEYBOARD_DEVICE != 0) || (BLE_CFG_HIDS_MOUSE_DEVICE != 0))
typedef struct
{
#if(BLE_CFG_HIDS_INPUT_REPORT_NB != 0)
  uint8_t ReportNotificationEnabled[BLE_CFG_HIDS_INPUT_REPORT_NB];
#endif
#if(BLE_CFG_HIDS_KEYBOARD_DEVICE != 0)
  uint8_t KeyboardInputNotificationEnabled;
#endif
#if(BLE_CFG_HIDS_MOUSE_DEVICE != 0)
  uint8_t MouseInputNotificationEnabled;
#endif
} HIDSAPP_Context_t;
#endif

typedef struct
{
  uint8_t modifiers;   /* Ctrl, Shift, Alt, GUI */
  uint8_t reserved;
  uint8_t keys[6];     /* până la 6 taste simultan */
} keyboard_report_t;


/* Private defines -----------------------------------------------------------*/
#define KEYBOARD_REPORT_MAP_SIZE  45
#define KEY_DELAY                 10   /* ms între apăsare și eliberare */

#define KBD_F13   0x68
#define KBD_F14   0x69
#define KBD_F15   0x6A
#define KBD_A   0x04
#define KBD_B   0x05
#define KBD_C   0x06

#define MOUSE_LEFT_BUTTON       0x01
#define MOUSE_MIDDLE_BUTTON     0x04
#define MOUSE_RIGHT_BUTTON      0x02

#define MOUSE_SPEED             10
#define MOUSE_STEP              5

#define ENABLED         1
#define DISABLED        0

  
/* Private macros ------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
static uint8_t report_keyboard_map[KEYBOARD_REPORT_MAP_SIZE] =
{
  0x05, 0x01,   /* USAGE_PAGE (Generic Desktop) */
  0x09, 0x06,   /* USAGE (Keyboard) */
  0xA1, 0x01,   /* COLLECTION (Application) */
  0x05, 0x07,   /*   USAGE_PAGE (Keyboard/Keypad) */
  0x19, 0xE0,   /*   USAGE_MINIMUM (Left Control) */
  0x29, 0xE7,   /*   USAGE_MAXIMUM (Right GUI) */
  0x15, 0x00,   /*   LOGICAL_MINIMUM (0) */
  0x25, 0x01,   /*   LOGICAL_MAXIMUM (1) */
  0x75, 0x01,   /*   REPORT_SIZE (1) */
  0x95, 0x08,   /*   REPORT_COUNT (8) */
  0x81, 0x02,   /*   INPUT (Data,Var,Abs)  - modificatori */
  0x95, 0x01,   /*   REPORT_COUNT (1) */
  0x75, 0x08,   /*   REPORT_SIZE (8) */
  0x81, 0x01,   /*   INPUT (Const)         - octet rezervat */
  0x95, 0x06,   /*   REPORT_COUNT (6) */
  0x75, 0x08,   /*   REPORT_SIZE (8) */
  0x15, 0x00,   /*   LOGICAL_MINIMUM (0) */
  0x25, 0x73,   /*   LOGICAL_MAXIMUM (115) */
  0x05, 0x07,   /*   USAGE_PAGE (Keyboard/Keypad) */
  0x19, 0x00,   /*   USAGE_MINIMUM (0) */
  0x29, 0x73,   /*   USAGE_MAXIMUM (115)   - include F13-F24 */
  0x81, 0x00,   /*   INPUT (Data,Array)    - tastele */
  0xC0          /* END_COLLECTION */
};

static uint8_t usb_hid_version[4] = {0x01, 0x01, 0x00, 0x03}; // BASE USB HID SPEC VERSION
static uint8_t invertx;
static uint8_t inverty;

/**
 * START of Section BLE_APP_CONTEXT
 */

#if((BLE_CFG_HIDS_INPUT_REPORT_NB != 0) || (BLE_CFG_HIDS_KEYBOARD_DEVICE != 0) || (BLE_CFG_HIDS_MOUSE_DEVICE != 0))
HIDSAPP_Context_t HIDSAPP_Context[BLE_CFG_HIDS_NUMBER];
#endif

/**
 * END of Section BLE_APP_CONTEXT
 */

/* Global variables ----------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Functions Definition ------------------------------------------------------*/
/* Private functions ----------------------------------------------------------*/
/* Public functions ----------------------------------------------------------*/
void HIDS_Notification(HIDS_App_Notification_evt_t *pNotification)
{
  switch(pNotification->HIDS_Evt_Opcode)
  {

#if(BLE_CFG_HIDS_INPUT_REPORT_NB != 0)
    case HIDS_REPORT_NOTIFICATION_ENABLED:
      {
        BLE_DBG_APP_MSG("HIDS_REPORT_NOTIFICATION_ENABLED (inst=%d, idx=%d)\n",
                        pNotification->Instance,
                        pNotification->Index);
        HIDSAPP_Context[pNotification->Instance].ReportNotificationEnabled[pNotification->Index] = ENABLED;
        aci_gatt_store_db(); /* Store CCCD value in GATT database: CCCD state restored if reset */
      }
      break;

    case HIDS_REPORT_NOTIFICATION_DISABLED:
      {
        BLE_DBG_APP_MSG("HIDS_REPORT_NOTIFICATION_DISABLED (inst=%d, idx=%d)\n",
                        pNotification->Instance,
                        pNotification->Index);
        HIDSAPP_Context[pNotification->Instance].ReportNotificationEnabled[pNotification->Index] = DISABLED;
        aci_gatt_store_db(); /* Store CCCD value in GATT database: CCCD state restored if reset */
      }
      break;
#endif
      
#if(BLE_CFG_HIDS_KEYBOARD_DEVICE != 0)
    case HIDS_KEYB_INPUT_NOTIFY_ENABLED:
      {
        BLE_DBG_APP_MSG("HIDS_KEYB_INPUT_NOTIFY_ENABLED\n");
        HIDSAPP_Context[pNotification->Index].KeyboardInputNotificationEnabled = ENABLED;
        aci_gatt_store_db(); /* Store CCCD value in GATT database: CCCD state restored if reset */
      }
      break;

    case HIDS_KEYB_INPUT_NOTIFY_DISABLED:
      {
        BLE_DBG_APP_MSG("HIDS_KEYB_INPUT_NOTIFY_DISABLED\n");
        HIDSAPP_Context[pNotification->Index].KeyboardInputNotificationEnabled = DISABLED;
        aci_gatt_store_db(); /* Store CCCD value in GATT database: CCCD state restored if reset */
      }
      break;
#endif

#if(BLE_CFG_HIDS_MOUSE_DEVICE != 0)          
    case HIDS_MOUSE_INPUT_NOTIFY_ENABLED:
      {
        BLE_DBG_APP_MSG("HIDS_MOUSE_INPUT_NOTIFY_ENABLED\n");
        HIDSAPP_Context[pNotification->Index].MouseInputNotificationEnabled = ENABLED;
        aci_gatt_store_db(); /* Store CCCD value in GATT database: CCCD state restored if reset */
      }
      break;

    case HIDS_MOUSE_INPUT_NOTIFY_DISABLED:
      {
        BLE_DBG_APP_MSG("HIDS_MOUSE_INPUT_NOTIFY_DISABLED\n");
        HIDSAPP_Context[pNotification->Index].MouseInputNotificationEnabled = DISABLED;
        aci_gatt_store_db(); /* Store CCCD value in GATT database: CCCD state restored if reset */
      }
      break;
#endif

#if(BLE_CFG_HIDS_OUTPUT_REPORT_NB != 0)
    case HIDS_OUTPUT_REPORT:
      {
        uint8_t i;
        
        BLE_DBG_APP_MSG("HIDS_OUTPUT_REPORT\n");
        BLE_DBG_HIDS_MSG("HID Instance %d Report %d \n", 
                          pNotification->Instance,
                          pNotification->Index); 
    
        for(i = 0; i < pNotification->ReportLength; i++)
          BLE_DBG_HIDS_MSG("Report[%d] 0x%X \n",
                           i,
                           pNotification->pReport[i]);
      }
      break;
#endif
    
#if((BLE_CFG_HIDS_MOUSE_DEVICE != 0) && (BLE_CFG_HIDS_MOUSE_INPUT_WRITE != 0))
    case HIDS_MOUSE_INPUT_REPORT:
      {
        uint8_t i;
        
        BLE_DBG_APP_MSG("HIDS_MOUSE_INPUT_REPORT\n");
        BLE_DBG_HIDS_MSG("HID Instance %d Report %d \n", 
                          pNotification->Instance,
                          pNotification->Index); 
    
        for(i = 0; i < pNotification->ReportLength; i++)
          BLE_DBG_HIDS_MSG("Report[%d] 0x%X \n",
                           i,
                           pNotification->pReport[i]);
      }
      break;
#endif
      
#if((BLE_CFG_HIDS_KEYBOARD_DEVICE != 0) && (BLE_CFG_HIDS_KEYBOARD_INPUT_WRITE != 0))
    case HIDS_KEYBOARD_INPUT_REPORT:
      {
        uint8_t i;
        
        BLE_DBG_APP_MSG("HIDS_KEYBOARD_INPUT_REPORT\n");
        BLE_DBG_HIDS_MSG("HID Instance %d Report %d \n", 
                          pNotification->Instance,
                          pNotification->Index); 
    
        for(i = 0; i < pNotification->ReportLength; i++)
          BLE_DBG_HIDS_MSG("Report[%d] 0x%X \n",
                           i,
                           pNotification->pReport[i]);
      }
      break;

    case HIDS_KEYBOARD_OUTPUT_REPORT:
      {
        uint8_t i;
        
        BLE_DBG_APP_MSG("HIDS_KEYBOARD_OUTPUT_REPORT\n");
        BLE_DBG_HIDS_MSG("HID Instance %d Report %d \n", 
                          pNotification->Instance,
                          pNotification->Index); 
    
        for(i = 0; i < pNotification->ReportLength; i++)
          BLE_DBG_HIDS_MSG("Report[%d] 0x%X \n",
                           i,
                           pNotification->pReport[i]);
      }
      break;
#endif
      
    default:
      break;
  }

  return;
}


void HIDSAPP_Init(void)
{
  tBleStatus result = BLE_STATUS_INVALID_PARAMS;

  /* Set the Keyboard Report Map */
  result = HIDS_Update_Char(REPORT_MAP_CHAR_UUID, 
                            0, 
                            0, 
                            sizeof(report_keyboard_map),
                            (uint8_t *)&report_keyboard_map);

  if( result != BLE_STATUS_SUCCESS )
  {
    APP_DBG_MSG("Sending of Report Map Failed error 0x%X\n", result);
  }

  /* Set the HID Information */
  result = HIDS_Update_Char(HID_INFORMATION_CHAR_UUID, 
                            0, 
                            0, 
                            4,
                            (uint8_t *)&usb_hid_version);

  if( result != BLE_STATUS_SUCCESS )
  {
    APP_DBG_MSG("Sending of HID INFORMATION Failed error 0x%X\n", result);
  }

  UTIL_SEQ_RegTask(1<< CFG_TASK_SW1_BUTTON_PUSHED_ID, UTIL_SEQ_RFU, SW1_Button_Action);
  UTIL_SEQ_RegTask(1<< CFG_TASK_SW2_BUTTON_PUSHED_ID, UTIL_SEQ_RFU, SW2_Button_Action);
  UTIL_SEQ_RegTask(1<< CFG_TASK_SW3_BUTTON_PUSHED_ID, UTIL_SEQ_RFU, SW3_Button_Action);
  
  invertx = 0;
  inverty = 0;

  return;
}


static void send_key(uint8_t keycode)
{
  keyboard_report_t report = {0};
  tBleStatus result;

  APP_DBG_MSG("send_key: keycode=0x%02X, conn=%d\n",
              keycode, APP_BLE_Get_Server_Connection_Status());

  if(APP_BLE_Get_Server_Connection_Status() == APP_BLE_CONNECTED_SERVER)
  {
    /* Tasta apasata */
    report.keys[0] = keycode;
    result = HIDS_Update_Char(REPORT_CHAR_UUID, 0, 0,
                              sizeof(keyboard_report_t), (uint8_t *)&report);
    if(result != BLE_STATUS_SUCCESS)
    {
      APP_DBG_MSG("Key press Failed error 0x%X\n", result);
    }
    else
    {
      APP_DBG_MSG("Key press OK: 0x%02X\n", keycode);
    }

    HAL_Delay(KEY_DELAY);

    /* Tasta eliberata */
    report.keys[0] = 0;
    result = HIDS_Update_Char(REPORT_CHAR_UUID, 0, 0,
                              sizeof(keyboard_report_t), (uint8_t *)&report);
    if(result != BLE_STATUS_SUCCESS)
    {
      APP_DBG_MSG("Key release Failed error 0x%X\n", result);
    }
    else
    {
      APP_DBG_MSG("Key release OK\n");
    }
  }
}

void SW1_Button_Action(void) { send_key(KBD_A); }
void SW2_Button_Action(void) { send_key(KBD_B); }
void SW3_Button_Action(void) { send_key(KBD_C); }

