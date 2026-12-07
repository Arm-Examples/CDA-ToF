/* CMSIS USB Device adapter for STM32C5 HAL2, full-speed single-buffer mode. */
#include <string.h>
#include "Driver_USBD.h"
#include "stm32_hal.h"
#include "stm32c5xx_hal_pcd.h"
#include "stm32c5xx_hal_cortex.h"
#include "mx_usb_drd_fs.h"

static hal_pcd_handle_t *pcd;
static ARM_USBD_SignalDeviceEvent_t device_event;
static ARM_USBD_SignalEndpointEvent_t endpoint_event;
static ARM_USBD_STATE state;
static uint32_t requested[16], transferred[16];
static uint32_t index_of(uint8_t ep) { return (ep & 15U) * 2U + (ep >> 7); }
static ARM_DRIVER_VERSION version(void) { return (ARM_DRIVER_VERSION){ARM_USBD_API_VERSION, 0x100}; }
static ARM_USBD_CAPABILITIES capabilities(void) { return (ARM_USBD_CAPABILITIES){0}; }
static int32_t result(hal_status_t s) { return s == HAL_OK ? ARM_DRIVER_OK : ARM_DRIVER_ERROR; }
static int32_t initialize(ARM_USBD_SignalDeviceEvent_t d, ARM_USBD_SignalEndpointEvent_t e) {
  device_event=d; endpoint_event=e; return ARM_DRIVER_OK;
}
static int32_t uninitialize(void) { return ARM_DRIVER_OK; }
static int32_t power(ARM_POWER_STATE s) {
  if (s == ARM_POWER_FULL) {
    pcd=mx_usb_drd_fs_device_init();
    return pcd ? ARM_DRIVER_OK : ARM_DRIVER_ERROR;
  }
  if (s == ARM_POWER_OFF) { if(pcd) HAL_PCD_Stop(pcd); return ARM_DRIVER_OK; }
  return ARM_DRIVER_ERROR_UNSUPPORTED;
}
static int32_t connect(void) { return result(HAL_PCD_Start(pcd)); }
static int32_t disconnect(void) { return result(HAL_PCD_Stop(pcd)); }
static ARM_USBD_STATE getstate(void) { return state; }
static int32_t wakeup(void) { return ARM_DRIVER_ERROR_UNSUPPORTED; }
static int32_t address(uint8_t a) { return result(HAL_PCD_SetDeviceAddress(pcd,a)); }
static int32_t setup(uint8_t *p) { memcpy(p,pcd->setup,8); return ARM_DRIVER_OK; }
static int32_t configure(uint8_t ep,uint8_t type,uint16_t mps) {
  if ((ep & 15U)>=8 || mps>64) return ARM_DRIVER_ERROR_PARAMETER;
  /* Reserve 128 bytes per endpoint number: OUT then IN. */
  HAL_PCD_PMAConfig(pcd,ep,HAL_PCD_SNG_BUF,128U+(ep & 15U)*128U+(ep>>7)*64U);
  return result(HAL_PCD_OpenEndpoint(pcd,ep,mps,(hal_pcd_ep_type_t)type));
}
static int32_t unconfigure(uint8_t ep) { return result(HAL_PCD_CloseEndpoint(pcd,ep)); }
static int32_t stall(uint8_t ep,bool s) { return result(s ? HAL_PCD_SetEndpointStall(pcd,ep) : HAL_PCD_ClearEndpointStall(pcd,ep)); }
static int32_t transfer(uint8_t ep,uint8_t *data,uint32_t num) {
  requested[index_of(ep)]=num; transferred[index_of(ep)]=0;
  return result(ep & 0x80 ? HAL_PCD_SetEndpointTransmit(pcd,ep,data,num) : HAL_PCD_SetEndpointReceive(pcd,ep,data,num));
}
static uint32_t transfer_result(uint8_t ep) { return transferred[index_of(ep)]; }
static int32_t abort_transfer(uint8_t ep) { return result(HAL_PCD_AbortEndpointTransfer(pcd,ep)); }
static uint16_t frame(void) { return (uint16_t)HAL_PCD_GetCurrentFrame(pcd); }
void HAL_PCD_ResetCallback(hal_pcd_handle_t *h) {
  (void)h; state=(ARM_USBD_STATE){.vbus=1,.speed=ARM_USB_SPEED_FULL,.active=1};
  if(device_event)device_event(ARM_USBD_EVENT_RESET);
}
void HAL_PCD_SetupStageCallback(hal_pcd_handle_t *h) {
  /* HAL commits a pending address on the control status IN completion. */
  if ((h->setup[0] & 0xFFFFU)==0x0500U) HAL_PCD_SetDeviceAddress(h,(h->setup[0]>>16)&0x7FU);
  if(endpoint_event)endpoint_event(0,ARM_USBD_EVENT_SETUP);
}
void HAL_PCD_DataOutStageCallback(hal_pcd_handle_t *h,uint8_t ep) {
  transferred[index_of(ep)]=HAL_PCD_EP_GetRxCount(h,ep);
  if(endpoint_event)endpoint_event(ep,ARM_USBD_EVENT_OUT);
}
void HAL_PCD_DataInStageCallback(hal_pcd_handle_t *h,uint8_t ep) {
  (void)h; ep|=0x80; transferred[index_of(ep)]=requested[index_of(ep)];
  if(endpoint_event)endpoint_event(ep,ARM_USBD_EVENT_IN);
}
void HAL_PCD_SuspendCallback(hal_pcd_handle_t *h) { (void)h; state.active=0; if(device_event)device_event(ARM_USBD_EVENT_SUSPEND); }
void HAL_PCD_ResumeCallback(hal_pcd_handle_t *h) { (void)h; state.active=1; if(device_event)device_event(ARM_USBD_EVENT_RESUME); }
ARM_DRIVER_USBD Driver_USBD0={version,capabilities,initialize,uninitialize,power,connect,disconnect,getstate,wakeup,address,setup,configure,unconfigure,stall,transfer,transfer_result,abort_transfer,frame};
