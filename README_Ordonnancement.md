# Application de démonstration de l'ordonnancement FreeRTOS

## Description

Cette application démontre la politique d'ordonnancement de FreeRTOS pour des tâches de même priorité à travers un chenillard de 4 LEDs.

## Code corrigé pour main.c

```c
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "gpio.h"

// ================================================================
// DEMONSTRATION ORDONNANCEMENT FREERTOS - CHENILLARD 4 LEDS
// ================================================================

// Handles des tâches
TaskHandle_t led1TaskHandle = NULL;
TaskHandle_t led2TaskHandle = NULL;
TaskHandle_t led3TaskHandle = NULL;
TaskHandle_t led4TaskHandle = NULL;

// Variables de contrôle
volatile uint8_t timeSlicingMode = 1;      // 1 = Round-Robin, 0 = Coopératif
volatile uint8_t chenillardEnabled = 1;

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

// ================================================================
// FONCTION MAIN
// ================================================================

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
    for (;;)
    {
        if (chenillardEnabled)
        {
            // Allumer LED 1
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
            
            // Simulation de travail intensif (assez long pour être observable)
            for (volatile uint32_t i = 0; i < 1000000; i++) {
                task1_counter++;
            }
            
            // Éteindre LED 1
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
            
            // Comportement selon le mode d'ordonnancement
            if (timeSlicingMode == 0) {
                // Mode COOPÉRATIF - OBLIGÉ de faire taskYIELD() pour laisser la main
                taskYIELD();
            }
            // En mode ROUND-ROBIN (timeSlicingMode = 1), le scheduler fait 
            // la commutation automatiquement toutes les 1ms
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(10));  // Pause si désactivé
        }
    }
}

// Tâche LED 2 (PD13) - Orange  
void Led2Task(void *pvParameters)
{
    for (;;)
    {
        if (chenillardEnabled)
        {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);
            
            for (volatile uint32_t i = 0; i < 1000000; i++) {
                task2_counter++;
            }
            
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET);
            
            if (timeSlicingMode == 0) {
                taskYIELD();
            }
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

// Tâche LED 3 (PD14) - Verte
void Led3Task(void *pvParameters)
{
    for (;;)
    {
        if (chenillardEnabled)
        {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
            
            for (volatile uint32_t i = 0; i < 1000000; i++) {
                task3_counter++;
            }
            
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
            
            if (timeSlicingMode == 0) {
                taskYIELD();
            }
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

// Tâche LED 4 (PD15) - Bleue
void Led4Task(void *pvParameters)
{
    for (;;)
    {
        if (chenillardEnabled)
        {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET);
            
            for (volatile uint32_t i = 0; i < 1000000; i++) {
                task4_counter++;
            }
            
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET);
            
            if (timeSlicingMode == 0) {
                taskYIELD();
            }
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

// ================================================================
// INTERRUPTION BOUTON - CHANGEMENT DE MODE
// ================================================================

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    
    if (GPIO_Pin == GPIO_PIN_0)
    {
        // Basculement entre modes d'ordonnancement
        timeSlicingMode = !timeSlicingMode;
        
        // Reset des compteurs pour observer le nouveau mode
        task1_counter = 0;
        task2_counter = 0;
        task3_counter = 0;
        task4_counter = 0;
        
        // Indication visuelle du changement de mode
        // Clignotement rapide de toutes les LEDs
        for (int i = 0; i < 3; i++) {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, GPIO_PIN_SET);
            for (volatile uint32_t j = 0; j < 200000; j++);
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, GPIO_PIN_RESET);
            for (volatile uint32_t j = 0; j < 200000; j++);
        }
    }
    
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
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

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM1) {
    HAL_IncTick();
  }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  // Debug
}
#endif
```

## Configuration FreeRTOS requise

Dans `FreeRTOSConfig.h`, modifiez ces paramètres pour tester :

```c
// AVEC Time Slicing (Round-Robin) :
#define configUSE_TIME_SLICING              1
#define configTICK_RATE_HZ                  1000    // 1ms tick

// SANS Time Slicing (Coopératif) :
#define configUSE_TIME_SLICING              0

// Autres paramètres :
#define configUSE_PREEMPTION                1       // Toujours activé
#define configMAX_PRIORITIES                8       // Suffisant
```

## Fonctionnement attendu

### Mode Round-Robin (configUSE_TIME_SLICING = 1)
- Les 4 LEDs s'allument en séquence automatiquement
- Commutation toutes les 1ms
- Répartition équitable du CPU (25% chacune)
- Comportement fluide et prévisible

### Mode Coopératif (configUSE_TIME_SLICING = 0)  
- Les 4 LEDs s'allument en séquence grâce aux `taskYIELD()`
- Commutation SEULEMENT aux points de yield
- Sans `taskYIELD()` : Une seule LED monopolise !

### Test interactif
- Bouton PA0 : Change le mode (simulation logicielle)
- Clignotement de toutes les LEDs = changement de mode
- Observation des différents comportements

## Expérience recommandée

1. **Compiler avec `configUSE_TIME_SLICING = 1`**
   - Observer le chenillard fluide

2. **Recompiler avec `configUSE_TIME_SLICING = 0`**
   - Observer le même comportement (grâce aux `taskYIELD()`)

3. **Commenter tous les `taskYIELD()`**
   - Observer qu'une seule LED reste allumée !
   - Cela démontre l'importance du coopératif

Cette application illustre parfaitement la différence entre ordonnancement préemptif (automatique) et coopératif (nécessite yields explicites).