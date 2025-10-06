/*
 * ================================================================
 * DEMONSTRATION ORDONNANCEMENT FREERTOS
 * Application de chenillard avec 4 LEDs de même priorité
 * ================================================================
 * 
 * Cette application démontre la politique d'ordonnancement de FreeRTOS
 * pour des tâches de même priorité.
 * 
 * MATÉRIEL REQUIS:
 * - 4 LEDs connectées sur PD12, PD13, PD14, PD15
 * - Bouton utilisateur sur PA0
 * 
 * FONCTIONNEMENT:
 * - Mode 1 (timeSlicingMode = 1) : Round-Robin automatique
 * - Mode 0 (timeSlicingMode = 0) : Coopératif avec taskYIELD()
 * - Appui bouton PA0 : Changement de mode (simulation)
 * 
 * OBSERVATION:
 * - Mode Round-Robin : Les LEDs se succèdent automatiquement
 * - Mode Coopératif : Les LEDs se succèdent grâce aux taskYIELD()
 * - Sans taskYIELD() en mode coopératif : Une seule LED monopolise
 */

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "gpio.h"

// ================================================================
// VARIABLES GLOBALES
// ================================================================

// Handles des tâches de chenillard
TaskHandle_t led1TaskHandle = NULL;
TaskHandle_t led2TaskHandle = NULL;
TaskHandle_t led3TaskHandle = NULL;
TaskHandle_t led4TaskHandle = NULL;

// Variables de contrôle
volatile uint8_t timeSlicingMode = 1;      // 1 = Round-Robin, 0 = Coopératif
volatile uint8_t chenillardEnabled = 1;    // Activation du chenillard

// Variables de debug pour observer l'ordonnancement
volatile uint32_t task1_counter = 0;
volatile uint32_t task2_counter = 0;
volatile uint32_t task3_counter = 0;
volatile uint32_t task4_counter = 0;

// ================================================================
// PROTOTYPES DE FONCTIONS
// ================================================================
void Led1Task(void *pvParameters);
void Led2Task(void *pvParameters);
void Led3Task(void *pvParameters);
void Led4Task(void *pvParameters);
void CreateSchedulingDemo(void);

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
            
            // Simulation de travail intensif (observable à l'œil)
            for (volatile uint32_t i = 0; i < 800000; i++) {
                task1_counter++;
            }
            
            // Éteindre LED 1
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
            
            // Comportement selon le mode d'ordonnancement
            if (timeSlicingMode == 0) {
                // Mode COOPÉRATIF - DOIT faire taskYIELD() pour laisser la main
                taskYIELD();
            }
            // En mode ROUND-ROBIN, le scheduler fait la commutation automatiquement
        }
        else
        {
            // Pause si chenillard désactivé
            vTaskDelay(pdMS_TO_TICKS(10));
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
            // Allumer LED 2
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);
            
            // Simulation de travail intensif
            for (volatile uint32_t i = 0; i < 800000; i++) {
                task2_counter++;
            }
            
            // Éteindre LED 2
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
            // Allumer LED 3
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
            
            // Simulation de travail intensif
            for (volatile uint32_t i = 0; i < 800000; i++) {
                task3_counter++;
            }
            
            // Éteindre LED 3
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
            // Allumer LED 4
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET);
            
            // Simulation de travail intensif
            for (volatile uint32_t i = 0; i < 800000; i++) {
                task4_counter++;
            }
            
            // Éteindre LED 4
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
// FONCTION D'INITIALISATION
// ================================================================

void CreateSchedulingDemo(void)
{
    // LEDs initialement éteintes
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, GPIO_PIN_RESET);
    
    // Création des 4 tâches avec la MÊME PRIORITÉ
    // C'est ici que la politique d'ordonnancement entre en jeu !
    xTaskCreate(Led1Task, "LED1_Task", 256, NULL, tskIDLE_PRIORITY + 2, &led1TaskHandle);
    xTaskCreate(Led2Task, "LED2_Task", 256, NULL, tskIDLE_PRIORITY + 2, &led2TaskHandle);
    xTaskCreate(Led3Task, "LED3_Task", 256, NULL, tskIDLE_PRIORITY + 2, &led3TaskHandle);
    xTaskCreate(Led4Task, "LED4_Task", 256, NULL, tskIDLE_PRIORITY + 2, &led4TaskHandle);
    
    printf("Demo ordonnancement créée:\n");
    printf("- 4 tâches de priorité %d\n", tskIDLE_PRIORITY + 2);
    printf("- Mode initial: %s\n", timeSlicingMode ? "Round-Robin" : "Coopératif");
    printf("- Bouton PA0: Changement de mode\n");
}

// ================================================================
// INTERRUPTION BOUTON - CHANGEMENT DE MODE
// ================================================================

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    
    if (GPIO_Pin == GPIO_PIN_0)
    {
        // Basculement entre les modes d'ordonnancement
        timeSlicingMode = !timeSlicingMode;
        
        // Reset des compteurs pour observation du nouveau mode
        task1_counter = 0;
        task2_counter = 0;
        task3_counter = 0;
        task4_counter = 0;
        
        // Indication visuelle du changement de mode
        // Clignotement rapide de toutes les LEDs
        for (int i = 0; i < 3; i++) {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, GPIO_PIN_SET);
            for (volatile uint32_t j = 0; j < 100000; j++);
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, GPIO_PIN_RESET);
            for (volatile uint32_t j = 0; j < 100000; j++);
        }
        
        printf("\nMode changé: %s\n", timeSlicingMode ? "Round-Robin" : "Coopératif");
    }
    
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

// ================================================================
// FONCTIONS UTILITAIRES DE DEBUG
// ================================================================

void PrintSchedulingStats(void)
{
    printf("\n=== STATISTIQUES ORDONNANCEMENT ===\n");
    printf("Mode actuel: %s\n", timeSlicingMode ? "Round-Robin" : "Coopératif");
    printf("Compteurs d'exécution:\n");
    printf("  Tâche LED1: %lu\n", task1_counter);
    printf("  Tâche LED2: %lu\n", task2_counter);
    printf("  Tâche LED3: %lu\n", task3_counter);
    printf("  Tâche LED4: %lu\n", task4_counter);
    
    uint32_t total = task1_counter + task2_counter + task3_counter + task4_counter;
    if (total > 0) {
        printf("Répartition CPU:\n");
        printf("  LED1: %.1f%%\n", (float)task1_counter * 100.0f / total);
        printf("  LED2: %.1f%%\n", (float)task2_counter * 100.0f / total);
        printf("  LED3: %.1f%%\n", (float)task3_counter * 100.0f / total);
        printf("  LED4: %.1f%%\n", (float)task4_counter * 100.0f / total);
    }
    printf("=====================================\n");
}

// ================================================================
// EXEMPLE D'UTILISATION DANS MAIN.C
// ================================================================

/*
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    
    // Initialiser la démo d'ordonnancement
    CreateSchedulingDemo();
    
    // Démarrer le scheduler FreeRTOS
    vTaskStartScheduler();
    
    // Ne devrait jamais arriver ici
    while (1) {}
}
*/

// ================================================================
// CONFIGURATION FREERTOS RECOMMANDÉE
// ================================================================

/*
Dans FreeRTOSConfig.h, pour tester les deux modes:

// Pour activer le Round-Robin (time slicing):
#define configUSE_TIME_SLICING              1
#define configTICK_RATE_HZ                  1000    // 1ms tick

// Pour désactiver le Round-Robin (mode coopératif):
#define configUSE_TIME_SLICING              0

// Autres paramètres importants:
#define configUSE_PREEMPTION                1       // Toujours activé
#define configMAX_PRIORITIES                8       // Suffisant
#define configMINIMAL_STACK_SIZE            128     // Taille pile
*/

// ================================================================
// OBSERVATIONS ATTENDUES
// ================================================================

/*
AVEC configUSE_TIME_SLICING = 1 (Round-Robin):
- Les 4 LEDs s'allument en séquence régulière
- Commutation automatique toutes les 1ms (configTICK_RATE_HZ)
- Répartition équitable du CPU entre les 4 tâches
- Comportement fluide et prévisible

AVEC configUSE_TIME_SLICING = 0 (Coopératif):
- Les 4 LEDs s'allument en séquence SEULEMENT grâce aux taskYIELD()
- Sans taskYIELD(): Une seule tâche monopolise le CPU !
- Commutation UNIQUEMENT aux points de yield explicites
- Répartition dépendante de la logique applicative

EXPÉRIENCE:
1. Compiler avec configUSE_TIME_SLICING = 1
2. Observer le chenillard fluide
3. Recompiler avec configUSE_TIME_SLICING = 0
4. Observer le même comportement (grâce aux taskYIELD())
5. Commenter les taskYIELD() en mode coopératif
6. Observer qu'une seule LED reste allumée !
*/