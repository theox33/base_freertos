#include "tp.h"
#include "tpl_os.h"

#define LED_RED LED5
#define LED_GREEN LED4
#define LED_BLUE LED6
#define LED_ORANGE LED3

#define ON 1
#define OFF 0

FUNC(int, OS_APPL_CODE) main(void)
{
  initBoard();
  StartOS(OSDEFAULTAPPMODE);
  return 0;
}

void setLED(uint8_t led, uint8_t state)
{
  if (state == ON) {
    ledOn(led);
  } else {
    ledOff(led);
  }
}

static uint8_t fuelInTank = 100; // initial fuel level
static uint8_t carStalled = 0; // car is running, 1 if stalled
static uint64_t distance = 0; // distance traveled

static int8_t antibounce = 0;

// Button
ISR(ISR_BP)
{
  /* Start debounce alarm: after 30 ticks (~30 ms if 1ms tick) */
  if (antibounce == 0) {
    antibounce = 1;
    SetEvent(taskControl, evFillTank);
    SetRelAlarm(DebounceAlarm, 300, 0);
  }
}
TASK(T_ANTI_BOUNCE)
{
  antibounce = 0;
  TerminateTask();
}

// App

// Functions

void carStart() {
  if (fuelInTank > 0) {
    carStalled = 0;
    SetRelAlarm(alarmMonitoring, 500, 500);
    SetRelAlarm(alarmDistance, 100, 100);
  }
}

void carStall() {
  carStalled = 1;
  CancelAlarm(alarmMonitoring);
  CancelAlarm(alarmDistance);
}

// Tasks
TASK(taskMonitoring)
{
  GetResource(fuelMutex);
  fuelInTank -= 5; // simulate fuel consumption
  ReleaseResource(fuelMutex);
  SetEvent(taskControl, evFuel);
}
TASK(taskControl)
{
  // Check the fuel level at startup to determine if the car is stalled
  if (fuelInTank > 0) {
    carStalled = 0;
    SetRelAlarm(alarmDistance, 100, 100);
  }
  static EventMaskType evGot;
  while(1){
    WaitEvent(evFuel | evFillTank | evDistance);
    GetEvent(taskControl, &evGot);
    if (evGot & evFuel) {
      ClearEvent(evFuel);
      GetResource(fuelMutex);
      if (fuelInTank <= 0) {
        carStall();
      } else if (fuelInTank <= 20) {
        ReleaseResource(fuelMutex);
        setLED(LED_RED, ON);
        setLED(LED_GREEN, OFF);
      } else {
        ReleaseResource(fuelMutex);
        setLED(LED_RED, OFF);
        setLED(LED_GREEN, ON);
      }
    } else if (evGot & evFillTank) {
      ClearEvent(evFillTank);
      GetResource(fuelMutex);
      fuelInTank = 100;
      ReleaseResource(fuelMutex);
      if (carStalled) {
        carStart();
      }
    } else if (evGot & evDistance) {
      ClearEvent(evDistance);
      if (!carStalled) {
        distance += 1; // increment distance traveled
        if (distance % 2) ledOn(LED_BLUE);
        else ledOff(LED_BLUE);
      }
    }
  }
}

/*
 * This is necessary for ST libraries
 */
FUNC(void, OS_CODE) assert_failed(uint8_t* file, uint32_t line)
{
}
