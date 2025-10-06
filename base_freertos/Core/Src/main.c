#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "event_groups.h"
#include "semphr.h"
#include "gpio.h"

/*
 * Port of tp_surveillance_reservoir application to FreeRTOS
 * Implements the same tasks, alarms and ISR behaviour using FreeRTOS primitives.
 */

/* Event bits */
#define EV_FILL_TANK    (1 << 0)
#define EV_FUEL         (1 << 1)
#define EV_DISTANCE     (1 << 2)

/* Handles */
static TaskHandle_t taskControlHandle = NULL;
static TaskHandle_t taskMonitoringHandle = NULL;
static TaskHandle_t tAntiBounceHandle = NULL;

static SemaphoreHandle_t xFuelMutex = NULL;
static EventGroupHandle_t xEvents = NULL;

static TimerHandle_t monitoringTimer = NULL; /* periodic 500 ms */
static TimerHandle_t distanceTimer = NULL;   /* periodic 100 ms */
static TimerHandle_t debounceTimer = NULL;   /* one-shot 300 ms */

/* Application state */
static uint8_t fuelInTank = 100; /* initial fuel level */
static uint8_t carStalled = 0;   /* 1 if stalled */
static uint64_t distance_travelled = 0;
static int8_t antibounce = 0;

/* Prototypes */
void vTaskControl(void *pvParameters);
void vTaskMonitoring(void *pvParameters);
void vTaskAntiBounce(void *pvParameters);

void monitoringTimerCallback(TimerHandle_t xTimer);
void distanceTimerCallback(TimerHandle_t xTimer);
void debounceTimerCallback(TimerHandle_t xTimer);

/* LED helpers (map to LD pins in main.h) */
static inline void setLED(uint16_t ledPin, GPIO_PinState state)
{
  /* Use the port defined for LD4/LD3/LD5/LD6 in main.h (they share GPIOD on this board) */
  HAL_GPIO_WritePin(LD4_GPIO_Port, ledPin, state);
}

/* Map logical LEDs used in the original app to HW pins */
#define LED_RED_PIN   LD5_Pin  /* original LED5 -> LD5 */
#define LED_GREEN_PIN LD4_Pin  /* original LED4 -> LD4 */
#define LED_BLUE_PIN  LD6_Pin  /* original LED6 -> LD6 */
#define LED_ORANGE_PIN LD3_Pin

/* Car control helpers */
static void carStart(void)
{
  carStalled = 0;
  /* start monitoring and distance timers */
  if (xTimerStart(monitoringTimer, 0) != pdPASS) {
    /* ignore errors for now */
  }
  if (xTimerStart(distanceTimer, 0) != pdPASS) {
  }
}

static void carStall(void)
{
  carStalled = 1;
  xTimerStop(monitoringTimer, 0);
  xTimerStop(distanceTimer, 0);
}

void SystemClock_Config(void);

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  /* Create synchronization primitives */
  xFuelMutex = xSemaphoreCreateMutex();
  xEvents = xEventGroupCreate();

  /* Create timers (periods in ms) */
  monitoringTimer = xTimerCreate("monitoringTimer",
                   pdMS_TO_TICKS(500), /* period 500ms */
                   pdTRUE, /* auto-reload */
                   NULL,
                   monitoringTimerCallback);

  distanceTimer = xTimerCreate("distanceTimer",
                 pdMS_TO_TICKS(100),
                 pdTRUE,
                 NULL,
                 distanceTimerCallback);

  debounceTimer = xTimerCreate("debounceTimer",
                 pdMS_TO_TICKS(300),
                 pdFALSE, /* one-shot */
                 NULL,
                 debounceTimerCallback);

  /* Create tasks */
  xTaskCreate(vTaskControl, "taskControl", 256, NULL, tskIDLE_PRIORITY + 2, &taskControlHandle);
  xTaskCreate(vTaskMonitoring, "taskMonitoring", 256, NULL, tskIDLE_PRIORITY + 1, &taskMonitoringHandle);
  xTaskCreate(vTaskAntiBounce, "T_ANTI_BOUNCE", 128, NULL, tskIDLE_PRIORITY + 3, &tAntiBounceHandle);

  /* If there is fuel at startup, start the periodic alarms like in the original app */
  if (fuelInTank > 0) {
    carStalled = 0;
    /* Start the monitoring and distance timers. monitoringTimer was periodic; start it now */
    xTimerStart(monitoringTimer, 0);
    xTimerStart(distanceTimer, 0);
  } else {
    carStalled = 1;
  }

  /* Start scheduler */
  vTaskStartScheduler();

  /* Should never get here */
  while (1) { }
}

/* -------------------- Tasks -------------------- */
void vTaskMonitoring(void *pvParameters)
{
  for (;;)
  {
    /* Wait until notified by monitoringTimer callback */
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    /* Simulate fuel consumption */
    if (xSemaphoreTake(xFuelMutex, portMAX_DELAY) == pdTRUE) {
      if (fuelInTank >= 5) fuelInTank -= 5;
      else fuelInTank = 0;
      xSemaphoreGive(xFuelMutex);
    }

    /* Signal the control task that fuel changed */
    xEventGroupSetBits(xEvents, EV_FUEL);
  }
}

void vTaskControl(void *pvParameters)
{
  EventBits_t uxBits;

  for (;;)
  {
    uxBits = xEventGroupWaitBits(xEvents, EV_FUEL | EV_FILL_TANK | EV_DISTANCE, pdTRUE, pdFALSE, portMAX_DELAY);

    if (uxBits & EV_FUEL) {
      /* Handle fuel event */
      if (xSemaphoreTake(xFuelMutex, portMAX_DELAY) == pdTRUE) {
        if (fuelInTank == 0) {
          xSemaphoreGive(xFuelMutex);
          carStall();
        } else if (fuelInTank <= 20) {
          xSemaphoreGive(xFuelMutex);
          setLED(LED_RED_PIN, GPIO_PIN_SET);
          setLED(LED_GREEN_PIN, GPIO_PIN_RESET);
        } else {
          xSemaphoreGive(xFuelMutex);
          setLED(LED_RED_PIN, GPIO_PIN_RESET);
          setLED(LED_GREEN_PIN, GPIO_PIN_SET);
        }
      }
    }

    if (uxBits & EV_FILL_TANK) {
      /* Fill tank */
      if (xSemaphoreTake(xFuelMutex, portMAX_DELAY) == pdTRUE) {
        fuelInTank = 100;
        xSemaphoreGive(xFuelMutex);
      }
      if (carStalled) {
        carStart();
      }
    }

    if (uxBits & EV_DISTANCE) {
      if (!carStalled) {
        distance_travelled += 1;
        if (distance_travelled % 2) {
          setLED(LED_BLUE_PIN, GPIO_PIN_SET);
        } else {
          setLED(LED_BLUE_PIN, GPIO_PIN_RESET);
        }
      }
    }
  }
}

void vTaskAntiBounce(void *pvParameters)
{
  for(;;) {
    /* Wait until debounce timer notifies us */
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    antibounce = 0;
  }
}

/* -------------------- Timers -------------------- */
void monitoringTimerCallback(TimerHandle_t xTimer)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  if (taskMonitoringHandle != NULL) {
    vTaskNotifyGiveFromISR(taskMonitoringHandle, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}

void distanceTimerCallback(TimerHandle_t xTimer)
{
  /* set evDistance bit */
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  xEventGroupSetBitsFromISR(xEvents, EV_DISTANCE, &xHigherPriorityTaskWoken);
  portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void debounceTimerCallback(TimerHandle_t xTimer)
{
  /* notify anti-bounce task to clear antibounce flag */
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  if (tAntiBounceHandle != NULL) {
    vTaskNotifyGiveFromISR(tAntiBounceHandle, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}

/* -------------------- EXTI / Button ISR callback -------------------- */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  if (GPIO_Pin == B1_Pin)
  {
    /* emulate ISR_BP behaviour: start debounce and set event to fill tank */
    if (antibounce == 0) {
      antibounce = 1;
      xEventGroupSetBitsFromISR(xEvents, EV_FILL_TANK, &xHigherPriorityTaskWoken);
      /* start debounce timer (one-shot) */
      xTimerStartFromISR(debounceTimer, &xHigherPriorityTaskWoken);
      portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
  }
}
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
