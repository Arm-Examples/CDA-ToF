#include "stm32c562xx.h"
#include "cmsis_os2.h"

/* Bring-up counter inspected through CMSIS Developer Assistant. */
volatile uint32_t scheduler_ticks;
volatile int32_t acquisition_error;
extern int sensor_start(void);
extern int sensor_poll(void);
extern void stream_start(void);

static void acquisition(void *argument) {
  (void)argument;
  acquisition_error = sensor_start();
  for (;;) {
    scheduler_ticks++;
    if (!acquisition_error) sensor_poll();
    osDelay(5);
  }
}

int main(void) {
  SystemCoreClockUpdate();
  osKernelInitialize();
  stream_start();
  const osThreadAttr_t attr = {.name = "Acquisition", .stack_size = 4096U};
  osThreadNew(acquisition, NULL, &attr);
  osKernelStart();
  for (;;) {}
}
