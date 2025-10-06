#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "gpio.h"

// ================================================================
// DEMONSTRATION ORDONNANCEMENT FREERTOS - CHENILLARD 4 LEDS
// ================================================================

/*
INSTRUCTIONS D'UTILISATION :

1. AVEC TIME SLICING (Round-Robin) :
   Dans FreeRTOSConfig.h, configurez :
   #define configUSE_TIME_SLICING    1
   
   RÉSULTAT : Les 4 LEDs s'allument en séquence automatiquement
   Le scheduler commute toutes les 1ms entre les tâches de même priorité

2. SANS TIME SLICING (Coopératif) :
   Dans FreeRTOSConfig.h, configurez :
   #define configUSE_TIME_SLICING    0
   
   RÉSULTAT : Les 4 LEDs s'allument en séquence grâce aux taskYIELD()
   Sans les taskYIELD() : Une seule LED monopoliserait le CPU !

EXPÉRIENCE RECOMMANDÉE :
- Testez les deux configurations pour observer la différence
- Commentez les #if (configUSE_TIME_SLICING == 0) pour voir l'effet
  sans taskYIELD() en mode coopératif
*/

// Handles des tâches
TaskHandle_t led1TaskHandle = NULL;
TaskHandle_t led2TaskHandle = NULL;
TaskHandle_t led3TaskHandle = NULL;
TaskHandle_t led4TaskHandle = NULL;

// Compteurs pour observer l'ordonnancement
volatile uint32_t task1_counter = 0;
volatile uint32_t task2_counter = 0;
volatile uint32_t task3_counter = 0;
volatile uint32_t task4_counter = 0;

// Prototypes
void Led1Task(void *pvParameters);
void Led2Task(void *pvParameters);
void Led3Task(void *pvParameters);
void Led4Task(void *pvParameters);
void SystemClock_Config(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    
    // LEDs initialement éteintes (PD12, PD13, PD14, PD15)
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, GPIO_PIN_RESET);
    
    // Création des 4 tâches de chenillard avec la MÊME PRIORITÉ
    // C'est ici que la politique d'ordonnancement de FreeRTOS entre en jeu !
    xTaskCreate(Led1Task, "LED1", 256, NULL, tskIDLE_PRIORITY + 2, &led1TaskHandle);
    xTaskCreate(Led2Task, "LED2", 256, NULL, tskIDLE_PRIORITY + 2, &led2TaskHandle);
    xTaskCreate(Led3Task, "LED3", 256, NULL, tskIDLE_PRIORITY + 2, &led3TaskHandle);
    xTaskCreate(Led4Task, "LED4", 256, NULL, tskIDLE_PRIORITY + 2, &led4TaskHandle);

    // Démarrage du scheduler FreeRTOS
    vTaskStartScheduler();

    // Ne devrait jamais arriver ici
    while (1) { }
}

// ================================================================
// TÂCHES DE CHENILLARD - MÊME PRIORITÉ
// ================================================================

// Tâche LED 1 (PD12) - Rouge
void Led1Task(void *pvParameters)
{
    uint32_t cycle = 0;
    
    for (;;)
    {
        // Cycle de chenillard : LED1 active sur cycle 0
        if ((cycle % 4) == 0) {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
        }
        
        // Boucle de charge CPU (observable mais pas excessive)
        for (volatile uint32_t i = 0; i < 500000; i++) {
            task1_counter++;
        }
        
        cycle++;
        
        // Selon configUSE_TIME_SLICING dans FreeRTOSConfig.h :
        // Si = 1 (Round-Robin) : Commutation automatique par le scheduler
        // Si = 0 (Coopératif) : DOIT faire taskYIELD() pour laisser la main
        #if (configUSE_TIME_SLICING == 0)
            taskYIELD();  // Nécessaire en mode coopératif
        #endif
    }
}

// Tâche LED 2 (PD13) - Orange  
void Led2Task(void *pvParameters)
{
    uint32_t cycle = 0;
    
    for (;;)
    {
        // Cycle de chenillard : LED2 active sur cycle 1
        if ((cycle % 4) == 1) {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET);
        }
        
        // Boucle de charge CPU
        for (volatile uint32_t i = 0; i < 500000; i++) {
            task2_counter++;
        }
        
        cycle++;
        
        #if (configUSE_TIME_SLICING == 0)
            taskYIELD();
        #endif
    }
}

// Tâche LED 3 (PD14) - Verte
void Led3Task(void *pvParameters)
{
    uint32_t cycle = 0;
    
    for (;;)
    {
        // Cycle de chenillard : LED3 active sur cycle 2
        if ((cycle % 4) == 2) {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
        }
        
        // Boucle de charge CPU
        for (volatile uint32_t i = 0; i < 500000; i++) {
            task3_counter++;
        }
        
        cycle++;
        
        #if (configUSE_TIME_SLICING == 0)
            taskYIELD();
        #endif
    }
}

// Tâche LED 4 (PD15) - Bleue
void Led4Task(void *pvParameters)
{
    uint32_t cycle = 0;
    
    for (;;)
    {
        // Cycle de chenillard : LED4 active sur cycle 3
        if ((cycle % 4) == 3) {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET);
        }
        
        // Boucle de charge CPU
        for (volatile uint32_t i = 0; i < 500000; i++) {
            task4_counter++;
        }
        
        cycle++;
        
        #if (configUSE_TIME_SLICING == 0)
            taskYIELD();
        #endif
    }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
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