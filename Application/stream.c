#include <string.h>
#include "cmsis_compiler.h"
#include "cmsis_os2.h"
#include "sds.h"
#include "vl53l7cx_api.h"

typedef struct { uint8_t payload[192]; uint32_t tick; } Frame;
static osMessageQueueId_t queue;
static uint8_t stream_buffer[1024] __ALIGNED(4);
volatile uint32_t frames_sent, frames_dropped, stream_ready;
volatile int32_t stream_error;
void stream_submit(const VL53L7CX_ResultsData *r) {
  Frame f;
  /* Match Metadata/ToF.sds.yml in native zone order. All 64 little-endian
     distances precede the 64 status bytes. The tick belongs to the SDS header. */
  for (unsigned i=0;i<64;i++) {
    uint16_t d=(uint16_t)r->distance_mm[i];
    f.payload[2*i]=(uint8_t)d; f.payload[2*i+1]=(uint8_t)(d>>8);
    f.payload[128+i]=r->target_status[i];
  }
  f.tick=osKernelGetTickCount();
  /* Never block acquisition on a disconnected host or a full USB queue. */
  if (!stream_ready || osMessageQueuePut(queue,&f,0,0)!=osOK) frames_dropped++;
}
static void transport(void *arg) {
  (void)arg;
  sdsId_t id=NULL;
  while ((stream_error=sdsInit(NULL))!=SDS_OK) osDelay(500);
  for (;;) {
    stream_error=sdsExchange();
    if ((sdsFlags & SDS_FLAG_ALIVE)!=0) {
      if (!id) {
        sdsState=SDS_STATE_START;
        sdsFlagsModify(SDS_FLAG_START,SDS_FLAG_PLAYBACK);
        /* Start each recording with fresh measurements only. */
        osMessageQueueReset(queue);
        id=sdsOpen("ToF",sdsModeWrite,stream_buffer,sizeof(stream_buffer));
        if (id) { sdsState=SDS_STATE_ACTIVE; stream_ready=1; }
      }
      Frame f;
      while (id && osMessageQueueGet(queue,&f,NULL,0)==osOK) {
        if (sdsWrite(id,f.tick,f.payload,sizeof(f.payload))==sizeof(f.payload)) frames_sent++;
        else frames_dropped++;
      }
    } else {
      stream_ready=0;
      if (id) { sdsClose(id); id=NULL; }
      osMessageQueueReset(queue);
      sdsState=SDS_STATE_INACTIVE;
      sdsFlagsModify(0,SDS_FLAG_START);
    }
    /* SDS 3.1 heartbeat timeout is ten exchange calls (reference period 100 ms). */
    osDelay(100);
  }
}
void stream_start(void) {
  queue=osMessageQueueNew(4,sizeof(Frame),NULL);
  const osThreadAttr_t attr={.name="SDS transport",.stack_size=4096};
  if(queue)osThreadNew(transport,NULL,&attr);
}
