# Cours FreeRTOS - Système d'exploitation temps réel

## Table des matières
1. [Introduction à FreeRTOS](#1-introduction-à-freertos)
2. [Architecture et concepts fondamentaux](#2-architecture-et-concepts-fondamentaux)
3. [Configuration et initialisation](#3-configuration-et-initialisation)
4. [Gestion des tâches](#4-gestion-des-tâches)
5. [Mécanismes de synchronisation](#5-mécanismes-de-synchronisation)
6. [Communication inter-tâches](#6-communication-inter-tâches)
7. [Gestion du temps](#7-gestion-du-temps)
8. [Gestion des interruptions](#8-gestion-des-interruptions)
9. [Gestion de la mémoire](#9-gestion-de-la-mémoire)
10. [Debugging et optimisation](#10-debugging-et-optimisation)
11. [Exemples pratiques](#11-exemples-pratiques)

---

## 1. Introduction à FreeRTOS

### 1.1 Qu'est-ce que FreeRTOS ?

**FreeRTOS** (Free Real-Time Operating System) est un système d'exploitation temps réel open-source développé par Amazon Web Services. Il est spécialement conçu pour les microcontrôleurs et les systèmes embarqués avec des ressources limitées.

### 1.2 Caractéristiques principales

- **Temps réel** : Garantit des temps de réponse déterministes
- **Préemptif** : Scheduler basé sur les priorités
- **Multitâche** : Exécution concurrente de plusieurs tâches
- **Footprint minimal** : 4-12 KB de mémoire
- **Portable** : Support de 40+ architectures
- **Open source** : Licence MIT gratuite
- **Fiable** : Utilisé dans des millions de dispositifs

### 1.3 Domaines d'application

#### Systèmes embarqués
- IoT (Internet of Things)
- Capteurs intelligents
- Dispositifs médicaux
- Wearables

#### Applications industrielles
- Automatisation
- Contrôle de processus
- Robotique
- Instrumentation

#### Électronique grand public
- Appareils connectés
- Smart home
- Électroménager intelligent

#### Automobile et aérospatial
- Systèmes ADAS
- Infotainment
- Avionique
- Satellites

---

## 2. Architecture et concepts fondamentaux

### 2.1 Architecture générale

```
┌─────────────────────────────────────┐
│           Applications              │
├─────────────────────────────────────┤
│        API FreeRTOS/CMSIS          │
├─────────────────────────────────────┤
│         Kernel FreeRTOS            │
├─────────────────────────────────────┤
│     Port Layer (ARM Cortex-M4)     │
├─────────────────────────────────────┤
│         Hardware (STM32F407)       │
└─────────────────────────────────────┘
```

### 2.2 Concepts fondamentaux

#### 2.2.1 Tâches (Tasks)
Une **tâche** est une unité d'exécution indépendante qui possède :
- Sa propre pile (stack)
- Son contexte d'exécution
- Sa priorité
- Son état

#### 2.2.2 Scheduler (Ordonnanceur)
Le **scheduler** détermine quelle tâche doit s'exécuter à un moment donné selon :
- Les priorités des tâches
- Leur état (prête, bloquée, suspendue)
- L'algorithme de planification

#### 2.2.3 États des tâches

```
     ┌─────────────┐
     │   RUNNING   │ ◄──┐
     └─────────────┘    │
            │           │
            ▼           │
     ┌─────────────┐    │
     │    READY    │ ───┘
     └─────────────┘
            │
            ▼
     ┌─────────────┐
     │   BLOCKED   │
     └─────────────┘
            │
            ▼
     ┌─────────────┐
     │  SUSPENDED  │
     └─────────────┘
```

- **Running** : Tâche en cours d'exécution
- **Ready** : Tâche prête à s'exécuter
- **Blocked** : Tâche en attente d'un événement
- **Suspended** : Tâche suspendue manuellement

### 2.3 Context Switching (Commutation de contexte)

Le processus de sauvegarde/restauration du contexte d'une tâche pour passer à une autre :

1. Sauvegarde des registres de la tâche courante
2. Sélection de la nouvelle tâche
3. Restauration des registres de la nouvelle tâche
4. Reprise de l'exécution

---

## 3. Configuration et initialisation

### 3.1 Fichier FreeRTOSConfig.h

Le fichier `FreeRTOSConfig.h` contient toute la configuration du système. Voici les paramètres principaux de votre projet STM32F407 :

```c
// Configuration de base
#define configUSE_PREEMPTION                1       // Préemption activée
#define configCPU_CLOCK_HZ                  (SystemCoreClock)
#define configTICK_RATE_HZ                  1000    // 1 ms par tick
#define configMAX_PRIORITIES                56      // 56 niveaux de priorité
#define configMINIMAL_STACK_SIZE            128     // Taille minimale pile
#define configTOTAL_HEAP_SIZE               15360   // 15 KB de heap

// Fonctionnalités activées
#define configUSE_MUTEXES                   1
#define configUSE_RECURSIVE_MUTEXES         1
#define configUSE_COUNTING_SEMAPHORES       1
#define configUSE_TIMERS                    1

// Gestion mémoire
#define configSUPPORT_STATIC_ALLOCATION     1
#define configSUPPORT_DYNAMIC_ALLOCATION    1
#define USE_FreeRTOS_HEAP_4                         // Algorithme heap_4
```

### 3.2 Configuration des priorités d'interruption

```c
// Priorités d'interruption (très important pour Cortex-M)
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY    15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY           (15 << 4)
#define configMAX_SYSCALL_INTERRUPT_PRIORITY      (5 << 4)
```

**Règle importante** : Seules les interruptions avec une priorité ≥ `configMAX_SYSCALL_INTERRUPT_PRIORITY` peuvent appeler les API FreeRTOS.

### 3.3 Initialisation du système

```c
int main(void)
{
    // Initialisation du hardware
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    
    // Initialisation FreeRTOS
    MX_FREERTOS_Init();
    
    // Démarrage du scheduler
    osKernelStart();
    
    // Cette ligne ne devrait jamais être atteinte
    while (1) {}
}
```

---

## 4. Gestion des tâches

### 4.1 Création de tâches

#### 4.1.1 Avec l'API native FreeRTOS

```c
// Prototype de fonction de tâche
void vTaskFunction(void *pvParameters);

// Création d'une tâche
TaskHandle_t xTaskHandle;
BaseType_t xReturned;

xReturned = xTaskCreate(
    vTaskFunction,          // Fonction de la tâche
    "TaskName",            // Nom de la tâche
    256,                   // Taille de la pile (en mots)
    NULL,                  // Paramètre passé à la tâche
    tskIDLE_PRIORITY + 1,  // Priorité
    &xTaskHandle           // Handle de la tâche
);

if (xReturned == pdPASS) {
    // Tâche créée avec succès
}
```

#### 4.1.2 Avec l'API CMSIS-RTOS v2 (recommandée)

```c
// Déclaration d'une tâche
osThreadId_t myTaskHandle;
const osThreadAttr_t myTask_attributes = {
    .name = "myTask",
    .stack_size = 512 * 4,                    // En bytes
    .priority = (osPriority_t) osPriorityNormal,
};

// Fonction de la tâche
void StartMyTask(void *argument)
{
    for(;;)
    {
        // Code de la tâche
        osDelay(100);  // Délai de 100 ms
    }
}

// Création dans MX_FREERTOS_Init()
myTaskHandle = osThreadNew(StartMyTask, NULL, &myTask_attributes);
```

### 4.2 Priorités des tâches

Les priorités vont de 0 (la plus basse) à `configMAX_PRIORITIES - 1` (la plus haute).

```c
// Priorités prédéfinies CMSIS-RTOS
typedef enum {
    osPriorityNone          = 0,
    osPriorityIdle          = 1,
    osPriorityLow           = 8,
    osPriorityBelowNormal   = 16,
    osPriorityNormal        = 24,
    osPriorityAboveNormal   = 32,
    osPriorityHigh          = 40,
    osPriorityRealtime      = 48,
    osPriorityISR           = 56,
} osPriority_t;
```

### 4.3 Contrôle des tâches

```c
// Suspendre/reprendre une tâche
osThreadSuspend(myTaskHandle);
osThreadResume(myTaskHandle);

// Changer la priorité
osThreadSetPriority(myTaskHandle, osPriorityHigh);

// Terminer une tâche
osThreadTerminate(myTaskHandle);

// Obtenir des informations
osThreadState_t state = osThreadGetState(myTaskHandle);
osPriority_t priority = osThreadGetPriority(myTaskHandle);
```

### 4.4 Exemple pratique : Tâche clignotante

```c
void LedBlinkTask(void *argument)
{
    for(;;)
    {
        HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
        osDelay(500);  // Clignotement toutes les 500 ms
    }
}

// Dans MX_FREERTOS_Init()
const osThreadAttr_t ledTask_attributes = {
    .name = "LedBlink",
    .stack_size = 256 * 4,
    .priority = osPriorityLow,
};
osThreadNew(LedBlinkTask, NULL, &ledTask_attributes);
```

---

## 5. Mécanismes de synchronisation

### 5.1 Semaphores

#### 5.1.1 Semaphores binaires

Utilisés pour la synchronisation simple (signal/attente).

```c
osSemaphoreId_t binarySemHandle;

// Création
const osSemaphoreAttr_t binarySem_attributes = {
    .name = "BinarySem"
};
binarySemHandle = osSemaphoreNew(1, 0, &binarySem_attributes);

// Utilisation
// Dans une tâche productrice
osSemaphoreRelease(binarySemHandle);

// Dans une tâche consommatrice
if (osSemaphoreAcquire(binarySemHandle, osWaitForever) == osOK) {
    // Traitement après synchronisation
}
```

#### 5.1.2 Semaphores compteurs

Utilisés pour gérer l'accès à plusieurs ressources identiques.

```c
osSemaphoreId_t countingSemHandle;

// Création (3 ressources disponibles)
countingSemHandle = osSemaphoreNew(3, 3, NULL);

// Prendre une ressource
if (osSemaphoreAcquire(countingSemHandle, 1000) == osOK) {
    // Utilisation de la ressource
    
    // Libérer la ressource
    osSemaphoreRelease(countingSemHandle);
}
```

### 5.2 Mutex (Mutual Exclusion)

Utilisés pour protéger les sections critiques et éviter les accès concurrents.

```c
osMutexId_t mutexHandle;

// Création
const osMutexAttr_t mutex_attributes = {
    .name = "SharedResource",
    .attr_bits = osMutexPrioInherit,  // Héritage de priorité
};
mutexHandle = osMutexNew(&mutex_attributes);

// Utilisation
void AccessSharedResource(void)
{
    if (osMutexAcquire(mutexHandle, 1000) == osOK) {
        // Section critique - accès exclusif à la ressource
        sharedVariable++;
        
        // Libération du mutex
        osMutexRelease(mutexHandle);
    }
}
```

### 5.3 Event Groups

Permettent la synchronisation sur plusieurs événements simultanément.

```c
osEventFlagsId_t eventGroupHandle;

// Bits d'événements
#define EVENT_SENSOR_DATA_READY    (1UL << 0)
#define EVENT_COMMUNICATION_OK     (1UL << 1)
#define EVENT_CALIBRATION_DONE     (1UL << 2)

// Création
eventGroupHandle = osEventFlagsNew(NULL);

// Activer des événements
osEventFlagsSet(eventGroupHandle, EVENT_SENSOR_DATA_READY);

// Attendre plusieurs événements (AND)
uint32_t flags = osEventFlagsWait(
    eventGroupHandle,
    EVENT_SENSOR_DATA_READY | EVENT_COMMUNICATION_OK,
    osFlagsWaitAll,    // Attendre tous les événements
    5000               // Timeout 5 secondes
);

if (flags & EVENT_SENSOR_DATA_READY) {
    // Traitement des données capteur
}
```

---

## 6. Communication inter-tâches

### 6.1 Queues (Files d'attente)

Les queues permettent le transfert de données entre tâches de manière thread-safe.

#### 6.1.1 Création et utilisation basique

```c
osMessageQueueId_t queueHandle;

typedef struct {
    uint16_t sensorValue;
    uint32_t timestamp;
} SensorData_t;

// Création d'une queue pour 10 éléments
const osMessageQueueAttr_t queue_attributes = {
    .name = "SensorQueue"
};
queueHandle = osMessageQueueNew(10, sizeof(SensorData_t), &queue_attributes);

// Envoi de données (tâche productrice)
void SensorTask(void *argument)
{
    SensorData_t data;
    
    for(;;)
    {
        data.sensorValue = ReadSensor();
        data.timestamp = osKernelGetTickCount();
        
        if (osMessageQueuePut(queueHandle, &data, 0, 100) != osOK) {
            // Erreur ou queue pleine
        }
        
        osDelay(100);
    }
}

// Réception de données (tâche consommatrice)
void ProcessingTask(void *argument)
{
    SensorData_t receivedData;
    
    for(;;)
    {
        if (osMessageQueueGet(queueHandle, &receivedData, NULL, osWaitForever) == osOK) {
            // Traitement des données reçues
            ProcessSensorData(&receivedData);
        }
    }
}
```

#### 6.1.2 Queues avec priorité

```c
// Envoi avec priorité
osMessageQueuePut(queueHandle, &urgentData, osMsgPriorityHigh, 0);
osMessageQueuePut(queueHandle, &normalData, osMsgPriorityNormal, 0);
```

### 6.2 Task Notifications

Mécanisme léger pour notifier une tâche spécifique.

```c
// Notifier une tâche depuis une autre tâche
osThreadFlagsSet(targetTaskHandle, 0x01);

// Notifier depuis une interruption
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BUTTON_Pin) {
        osThreadFlagsSet(buttonTaskHandle, 0x01);
    }
}

// Attendre une notification dans la tâche
void ButtonTask(void *argument)
{
    for(;;)
    {
        uint32_t flags = osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
        
        if (flags & 0x01) {
            // Bouton pressé - traitement
            HandleButtonPress();
        }
    }
}
```

### 6.3 Stream Buffers et Message Buffers

Pour le transfert de données de taille variable.

```c
// Stream Buffer - données continues
StreamBufferHandle_t streamBuffer;
streamBuffer = xStreamBufferCreate(1024, 10);  // 1KB buffer, trigger à 10 bytes

// Écriture
size_t written = xStreamBufferSend(streamBuffer, data, dataLength, 100);

// Lecture
size_t read = xStreamBufferReceive(streamBuffer, buffer, bufferSize, portMAX_DELAY);
```

---

## 7. Gestion du temps

### 7.1 Délais et temporisation

#### 7.1.1 Délais simples

```c
// Délai bloquant
osDelay(1000);  // Attendre 1 seconde

// Délai jusqu'à un moment précis
uint32_t previousWakeTime = osKernelGetTickCount();
for(;;)
{
    // Tâche périodique toutes les 100 ms
    osDelayUntil(&previousWakeTime, 100);
    
    // Code de la tâche périodique
    PeriodicFunction();
}
```

#### 7.1.2 Timeouts dans les API

```c
// Timeout sur réception de queue
osStatus_t status = osMessageQueueGet(queueHandle, &data, NULL, 5000);
if (status == osErrorTimeout) {
    // Timeout - aucune donnée reçue en 5 secondes
}

// Timeout sur acquisition de mutex
if (osMutexAcquire(mutexHandle, 1000) == osErrorTimeout) {
    // Impossible d'acquérir le mutex en 1 seconde
}
```

### 7.2 Software Timers

Les timers logiciels permettent d'exécuter des fonctions à intervalles réguliers.

```c
osTimerId_t timerHandle;

// Fonction callback du timer
void TimerCallback(void *argument)
{
    // Code exécuté périodiquement
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
}

// Création d'un timer périodique
const osTimerAttr_t timer_attributes = {
    .name = "BlinkTimer"
};
timerHandle = osTimerNew(TimerCallback, osTimerPeriodic, NULL, &timer_attributes);

// Démarrage du timer (500 ms)
osTimerStart(timerHandle, 500);

// Contrôle du timer
osTimerStop(timerHandle);
osTimerStart(timerHandle, 1000);  // Changer la période
osTimerDelete(timerHandle);       // Supprimer le timer
```

### 7.3 Gestion du temps système

```c
// Obtenir le tick count actuel
uint32_t currentTick = osKernelGetTickCount();

// Convertir entre ticks et millisecondes
uint32_t ticks = osKernelGetTickFreq() / 1000 * milliseconds;

// Obtenir le temps système en microsecondes (si disponible)
uint64_t microTime = osKernelGetSysTimerCount();
```

---

## 8. Gestion des interruptions

### 8.1 API thread-safe pour interruptions

Les API FreeRTOS ont des versions spéciales pour être utilisées dans les interruptions.

```c
// Dans une interruption
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    
    if (htim->Instance == TIM2) {
        // Notifier une tâche depuis l'interruption
        vTaskNotifyGiveFromISR(sensorTaskHandle, &xHigherPriorityTaskWoken);
        
        // Envoyer dans une queue depuis l'interruption
        SensorData_t data = {.value = ADC_Read(), .timestamp = xTaskGetTickCountFromISR()};
        xQueueSendFromISR(sensorQueueHandle, &data, &xHigherPriorityTaskWoken);
        
        // Force le context switch si nécessaire
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}
```

### 8.2 Configuration des priorités d'interruption

```c
// Configuration dans stm32f4xx_it.c
void EXTI0_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}

// Dans main.c - configuration de la priorité
void MX_GPIO_Init(void)
{
    // Configuration du GPIO...
    
    // Priorité d'interruption compatible FreeRTOS
    HAL_NVIC_SetPriority(EXTI0_IRQn, 6, 0);  // Priorité ≥ 5
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}
```

### 8.3 Déférement d'interruption

Pour minimiser le temps passé dans l'interruption :

```c
// Interruption courte
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    
    // Simple notification pour traitement différé
    xTaskNotifyFromISR(uartTaskHandle, 0x01, eSetBits, &xHigherPriorityTaskWoken);
    
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

// Traitement différé dans une tâche
void UartProcessingTask(void *argument)
{
    for(;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        
        // Traitement long des données UART
        ProcessReceivedData();
    }
}
```

---

## 9. Gestion de la mémoire

### 9.1 Algorithmes de heap

FreeRTOS propose 5 algorithmes de gestion mémoire. Votre projet utilise **heap_4**.

#### 9.1.1 Heap_4 (recommandé)

- Fusion des blocs libres adjacents
- Évite la fragmentation
- Permet `malloc()` et `free()`

```c
// Configuration dans FreeRTOSConfig.h
#define configTOTAL_HEAP_SIZE    15360  // 15 KB

// Utilisation
void *ptr = pvPortMalloc(1024);
if (ptr != NULL) {
    // Utilisation de la mémoire
    vPortFree(ptr);
}
```

#### 9.1.2 Monitoring de la mémoire

```c
// Obtenir l'espace libre
size_t freeHeapSize = xPortGetFreeHeapSize();

// Obtenir la taille minimale atteinte
size_t minimumEverFreeHeapSize = xPortGetMinimumEverFreeHeapSize();

// Vérifier la pile d'une tâche
UBaseType_t stackHighWaterMark = uxTaskGetStackHighWaterMark(taskHandle);
```

### 9.2 Allocation statique vs dynamique

```c
// Allocation statique (configurée dans votre projet)
#define configSUPPORT_STATIC_ALLOCATION    1

// Buffer statique pour une tâche
StaticTask_t xTaskBuffer;
StackType_t xStack[configMINIMAL_STACK_SIZE];

TaskHandle_t xTaskCreateStatic(
    vTaskCode,
    "StaticTask",
    configMINIMAL_STACK_SIZE,
    NULL,
    tskIDLE_PRIORITY,
    xStack,
    &xTaskBuffer
);

// Queue statique
StaticQueue_t xStaticQueue;
uint8_t ucQueueStorageArea[QUEUE_LENGTH * ITEM_SIZE];

QueueHandle_t xQueueCreateStatic(
    QUEUE_LENGTH,
    ITEM_SIZE,
    ucQueueStorageArea,
    &xStaticQueue
);
```

---

## 10. Debugging et optimisation

### 10.1 Outils de debugging

#### 10.1.1 Assert et error handling

```c
// Configuration d'assert personnalisé
#define configASSERT(x) if ((x) == 0) {taskDISABLE_INTERRUPTS(); for( ;; );}

// Hook pour erreurs de pile
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    // Gestion de l'erreur de débordement de pile
    printf("Stack overflow in task: %s\n", pcTaskName);
    for(;;);
}

// Hook pour allocation mémoire échouée
void vApplicationMallocFailedHook(void)
{
    // Gestion d'erreur d'allocation mémoire
    printf("Malloc failed!\n");
    for(;;);
}
```

#### 10.1.2 Monitoring des tâches

```c
void PrintTaskStats(void)
{
    TaskStatus_t *pxTaskStatusArray;
    volatile UBaseType_t uxArraySize, x;
    uint32_t ulTotalRunTime, ulStatsAsPercentage;

    // Obtenir le nombre de tâches
    uxArraySize = uxTaskGetNumberOfTasks();

    // Allouer un tableau pour les statistiques
    pxTaskStatusArray = pvPortMalloc(uxArraySize * sizeof(TaskStatus_t));

    if (pxTaskStatusArray != NULL) {
        // Remplir le tableau avec les statistiques
        uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, uxArraySize, &ulTotalRunTime);

        // Afficher les statistiques
        for (x = 0; x < uxArraySize; x++) {
            ulStatsAsPercentage = pxTaskStatusArray[x].ulRunTimeCounter / ulTotalRunTime;
            
            printf("Task: %s, Priority: %lu, CPU: %lu%%\n",
                   pxTaskStatusArray[x].pcTaskName,
                   pxTaskStatusArray[x].uxCurrentPriority,
                   ulStatsAsPercentage);
        }

        vPortFree(pxTaskStatusArray);
    }
}
```

### 10.2 Optimisation des performances

#### 10.2.1 Optimisation du tick rate

```c
// Tick rate plus faible pour économiser l'énergie
#define configTICK_RATE_HZ    100  // 10 ms au lieu de 1 ms

// Tick rate plus élevé pour plus de précision
#define configTICK_RATE_HZ    10000  // 0.1 ms
```

#### 10.2.2 Optimisation des priorités

```c
// Règles de priorité recommandées :
// - Tâches temps réel critique : priorité haute (40-48)
// - Tâches communication : priorité moyenne-haute (32-40)
// - Tâches traitement : priorité moyenne (24-32)
// - Tâches interface : priorité basse (8-24)
// - Tâches maintenance : priorité très basse (1-8)
```

### 10.3 Économie d'énergie

```c
// Configuration pour basse consommation
#define configUSE_TICKLESS_IDLE    1
#define configEXPECTED_IDLE_TIME_BEFORE_SLEEP    2

// Hook pour mode sleep
void vApplicationIdleHook(void)
{
    // Mode sleep quand le processeur est idle
    __WFI();  // Wait For Interrupt
}

// Hook pre/post sleep
void vApplicationSleep(TickType_t xExpectedIdleTime)
{
    // Préparation avant sleep
    // Arrêt des périphériques non essentiels
}
```

---

## 11. Exemples pratiques

### 11.1 Système d'acquisition de données

```c
// Structure de données capteur
typedef struct {
    float temperature;
    float humidity;
    uint32_t timestamp;
    uint8_t sensorId;
} SensorReading_t;

// Handles globaux
osMessageQueueId_t sensorQueueHandle;
osMutexId_t i2cMutexHandle;
osTimerId_t acquisitionTimerHandle;

// Tâche d'acquisition capteur température
void TempSensorTask(void *argument)
{
    SensorReading_t reading;
    
    for(;;)
    {
        // Attendre le signal du timer
        osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
        
        // Accès exclusif au bus I2C
        if (osMutexAcquire(i2cMutexHandle, 1000) == osOK) {
            reading.temperature = ReadTemperatureSensor();
            reading.sensorId = TEMP_SENSOR_ID;
            reading.timestamp = osKernelGetTickCount();
            
            osMutexRelease(i2cMutexHandle);
            
            // Envoyer vers la queue de traitement
            osMessageQueuePut(sensorQueueHandle, &reading, 0, 100);
        }
    }
}

// Tâche d'acquisition capteur humidité
void HumiditySensorTask(void *argument)
{
    SensorReading_t reading;
    
    for(;;)
    {
        osThreadFlagsWait(0x02, osFlagsWaitAny, osWaitForever);
        
        if (osMutexAcquire(i2cMutexHandle, 1000) == osOK) {
            reading.humidity = ReadHumiditySensor();
            reading.sensorId = HUMIDITY_SENSOR_ID;
            reading.timestamp = osKernelGetTickCount();
            
            osMutexRelease(i2cMutexHandle);
            
            osMessageQueuePut(sensorQueueHandle, &reading, 0, 100);
        }
    }
}

// Timer callback pour déclencher les acquisitions
void AcquisitionTimerCallback(void *argument)
{
    static uint32_t counter = 0;
    
    // Température toutes les secondes
    if (counter % 10 == 0) {
        osThreadFlagsSet(tempTaskHandle, 0x01);
    }
    
    // Humidité toutes les 2 secondes
    if (counter % 20 == 0) {
        osThreadFlagsSet(humidityTaskHandle, 0x02);
    }
    
    counter++;
}

// Tâche de traitement des données
void DataProcessingTask(void *argument)
{
    SensorReading_t reading;
    
    for(;;)
    {
        if (osMessageQueueGet(sensorQueueHandle, &reading, NULL, osWaitForever) == osOK) {
            // Traitement selon le type de capteur
            switch (reading.sensorId) {
                case TEMP_SENSOR_ID:
                    ProcessTemperature(reading.temperature, reading.timestamp);
                    break;
                    
                case HUMIDITY_SENSOR_ID:
                    ProcessHumidity(reading.humidity, reading.timestamp);
                    break;
            }
            
            // Sauvegarde en mémoire ou transmission
            SaveReading(&reading);
        }
    }
}
```

### 11.2 Machine à états avec FreeRTOS

```c
typedef enum {
    STATE_INIT,
    STATE_IDLE,
    STATE_MEASURING,
    STATE_TRANSMITTING,
    STATE_ERROR
} SystemState_t;

typedef enum {
    EVENT_START_MEASURE,
    EVENT_MEASURE_COMPLETE,
    EVENT_TRANSMIT_REQUEST,
    EVENT_TRANSMIT_COMPLETE,
    EVENT_ERROR
} SystemEvent_t;

// Variables globales
SystemState_t currentState = STATE_INIT;
osMessageQueueId_t eventQueueHandle;

void StateMachineTask(void *argument)
{
    SystemEvent_t event;
    
    for(;;)
    {
        // Attendre un événement
        if (osMessageQueueGet(eventQueueHandle, &event, NULL, osWaitForever) == osOK) {
            
            switch (currentState) {
                case STATE_INIT:
                    if (event == EVENT_START_MEASURE) {
                        currentState = STATE_MEASURING;
                        StartMeasurement();
                    }
                    break;
                    
                case STATE_IDLE:
                    if (event == EVENT_START_MEASURE) {
                        currentState = STATE_MEASURING;
                        StartMeasurement();
                    }
                    break;
                    
                case STATE_MEASURING:
                    if (event == EVENT_MEASURE_COMPLETE) {
                        currentState = STATE_IDLE;
                        ProcessMeasurement();
                    } else if (event == EVENT_ERROR) {
                        currentState = STATE_ERROR;
                        HandleError();
                    }
                    break;
                    
                case STATE_TRANSMITTING:
                    if (event == EVENT_TRANSMIT_COMPLETE) {
                        currentState = STATE_IDLE;
                    } else if (event == EVENT_ERROR) {
                        currentState = STATE_ERROR;
                        HandleError();
                    }
                    break;
                    
                case STATE_ERROR:
                    // Logique de récupération d'erreur
                    currentState = STATE_INIT;
                    break;
            }
        }
    }
}

// Fonction utilitaire pour envoyer des événements
void SendEvent(SystemEvent_t event)
{
    osMessageQueuePut(eventQueueHandle, &event, 0, 0);
}
```

### 11.3 Communication série non-bloquante

```c
typedef struct {
    uint8_t *data;
    uint16_t length;
    uint8_t priority;
} UartMessage_t;

osMessageQueueId_t uartTxQueueHandle;
osSemaphoreId_t uartTxSemaphoreHandle;

// Tâche de transmission UART
void UartTransmitTask(void *argument)
{
    UartMessage_t message;
    
    for(;;)
    {
        // Attendre un message à transmettre
        if (osMessageQueueGet(uartTxQueueHandle, &message, NULL, osWaitForever) == osOK) {
            
            // Transmission non-bloquante
            if (HAL_UART_Transmit_IT(&huart1, message.data, message.length) == HAL_OK) {
                // Attendre la fin de transmission
                osSemaphoreAcquire(uartTxSemaphoreHandle, osWaitForever);
            }
            
            // Libérer le buffer si alloué dynamiquement
            if (message.data != NULL) {
                vPortFree(message.data);
            }
        }
    }
}

// Callback de fin de transmission
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        osSemaphoreRelease(uartTxSemaphoreHandle);
    }
}

// Fonction utilitaire pour envoyer des données
osStatus_t SendUartData(uint8_t *data, uint16_t length, uint8_t priority)
{
    UartMessage_t message;
    
    // Allouer et copier les données
    message.data = pvPortMalloc(length);
    if (message.data == NULL) {
        return osErrorNoMemory;
    }
    
    memcpy(message.data, data, length);
    message.length = length;
    message.priority = priority;
    
    return osMessageQueuePut(uartTxQueueHandle, &message, priority, 1000);
}
```

---

## Conclusion

FreeRTOS est un RTOS puissant et flexible qui permet de développer des applications embarquées complexes de manière structurée. Les concepts clés à retenir :

1. **Architecture basée sur les tâches** : Décomposition en unités d'exécution indépendantes
2. **Scheduler préemptif** : Gestion automatique des priorités
3. **Mécanismes de synchronisation** : Semaphores, mutex, event groups
4. **Communication inter-tâches** : Queues, notifications, stream buffers
5. **Gestion du temps** : Délais, timers, périodicité
6. **API thread-safe** : Versions spéciales pour interruptions
7. **Gestion mémoire** : Algorithmes optimisés pour l'embarqué

La maîtrise de ces concepts permet de développer des applications temps réel robustes, déterministes et maintenables pour les systèmes embarqués.

---

## Ressources supplémentaires

- [Documentation officielle FreeRTOS](https://www.freertos.org/Documentation/RTOS_book.html)
- [Guide de référence API](https://www.freertos.org/a00106.html)
- [STM32 FreeRTOS Examples](https://github.com/STMicroelectronics/STM32CubeF4)
- [CMSIS-RTOS v2 API](https://arm-software.github.io/CMSIS_5/RTOS2/html/index.html)