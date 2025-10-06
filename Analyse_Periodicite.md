# Analyse de la périodicité des tâches FreeRTOS

## 2. Analyse

### Périodicité de la tâche

#### Problématique identifiée dans main.c

Dans l'application donnée, la tâche `BlinkTask` utilise la fonction `vTaskDelay()` dans une boucle infinie. Cette approche présente des limitations importantes qui empêchent d'obtenir une tâche purement périodique, particulièrement en présence de préemption.

#### Code actuel analysé (main.c)

```c
void BlinkTask(void *pvParameters)
{
    for (;;)
    {
        if(blinkEnabled_flag)
        {
          HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);  // Toggle LED
          vTaskDelay(pdMS_TO_TICKS(500));          // Périodicité 500 ms
        }
        else
        {
          xSemaphoreTake(xBlinkSemaphore, portMAX_DELAY);
        }
    }
}
```

### Approche pour mettre en évidence les limitations

#### 1. Problème fondamental de vTaskDelay()

##### 1.1 Délai relatif vs délai absolu

**Le problème de base :**
`vTaskDelay()` crée un délai **relatif** depuis le moment où elle est appelée.

```c
void BlinkTask(void *pvParameters)
{
    for (;;)
    {
        HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);  // Prend du temps d'exécution
        vTaskDelay(pdMS_TO_TICKS(500));          // Délai APRÈS l'exécution
    }
}
```

**Timeline problématique :**
```
t=0ms     : HAL_GPIO_TogglePin() commence
t=0.002ms : HAL_GPIO_TogglePin() termine
t=0.002ms : vTaskDelay(500ms) commence
t=500.002ms : Fin du délai, tâche se réveille

Cycle suivant :
t=500.002ms : HAL_GPIO_TogglePin() commence  
t=500.004ms : HAL_GPIO_TogglePin() termine
t=500.004ms : vTaskDelay(500ms) commence
t=1000.004ms : Fin du délai

Période réelle = 500.002ms (au lieu de 500.000ms)
```

##### 1.2 Accumulation de la dérive

**Conséquence :** Chaque cycle accumule le temps d'exécution du code.

```
Période théorique : 500.000 ms
Période réelle    : 500.000 ms + temps d'exécution

Après 1000 cycles : Erreur = 1000 × 0.002ms = 2ms
Après 1 heure     : Erreur = 7200 × 0.002ms = 14.4ms
```

La LED clignote de plus en plus lentement !

#### 2. Expérience simple pour démontrer le problème

##### 2.1 Test comparatif avec mesure de temps

```c
// Variables globales pour mesure
uint32_t cycle_times[100];
uint32_t cycle_count = 0;

// Version PROBLÉMATIQUE avec vTaskDelay()
void BlinkTask_WithDelay(void *pvParameters)
{
    uint32_t start_time = xTaskGetTickCount();
    
    for (;;)
    {
        if(blinkEnabled_flag)
        {
            // Mesure du début de cycle
            uint32_t current_time = xTaskGetTickCount();
            
            if (cycle_count < 100) {
                cycle_times[cycle_count] = current_time - start_time;
                cycle_count++;
            }
            
            HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
            vTaskDelay(pdMS_TO_TICKS(500));  // PROBLÈME ICI
        }
        else
        {
            xSemaphoreTake(xBlinkSemaphore, portMAX_DELAY);
            start_time = xTaskGetTickCount(); // Reset après suspension
        }
    }
}

// Résultats attendus (en ms) :
// Cycle 1: 500ms, Cycle 2: 1000ms, Cycle 3: 1500ms...
// MAIS en réalité: 500.002ms, 1000.004ms, 1500.006ms...
```

##### 2.2 Visualisation du problème

```c
void PrintResults(void)
{
    printf("=== ANALYSE AVEC vTaskDelay() ===\n");
    printf("Période attendue: 500ms\n");
    
    for (int i = 1; i < cycle_count; i++) {
        uint32_t period = cycle_times[i] - cycle_times[i-1];
        uint32_t expected = 500;
        int32_t error = period - expected;
        
        printf("Cycle %d: %lu ms (erreur: %ld ms)\n", i, period, error);
    }
    
    // Résultat typique :
    // Cycle 1: 500 ms (erreur: 0 ms)
    // Cycle 2: 500 ms (erreur: 0 ms)  <- Erreur non visible car résolution 1ms
    // ...
    // Cycle 50: 501 ms (erreur: 1 ms) <- Dérive visible !
    // Cycle 100: 502 ms (erreur: 2 ms)
}
```

#### 3. Solution : vTaskDelayUntil()

##### 3.1 Principe de fonctionnement

**Différence clé :** `vTaskDelayUntil()` programme des réveils à des instants **absolus**.

```c
void BlinkTask_Correct(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();  // Référence temporelle
    const TickType_t xFrequency = pdMS_TO_TICKS(500);
    
    for (;;)
    {
        if(blinkEnabled_flag)
        {
            // Réveil programmé à des moments FIXES
            vTaskDelayUntil(&xLastWakeTime, xFrequency);
            
            HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);  // Le temps d'exécution n'importe plus !
        }
        else
        {
            xSemaphoreTake(xBlinkSemaphore, portMAX_DELAY);
            xLastWakeTime = xTaskGetTickCount();  // Nouvelle référence après réveil
        }
    }
}
```

##### 3.2 Timeline correcte

**Avec vTaskDelayUntil() :**
```
xLastWakeTime = 0

Cycle 1:
vTaskDelayUntil(&xLastWakeTime=0, 500) → xLastWakeTime = 0+500 = 500
Réveil programmé à t=500ms
HAL_GPIO_TogglePin() à t=500ms (+ temps d'exécution)

Cycle 2:
vTaskDelayUntil(&xLastWakeTime=500, 500) → xLastWakeTime = 500+500 = 1000  
Réveil programmé à t=1000ms (PAS à t=500+temps_execution+500 !)
HAL_GPIO_TogglePin() à t=1000ms

Résultat : Réveils parfaitement réguliers à t=500, 1000, 1500, 2000...
```

##### 3.3 Pourquoi ça marche ?

**Point clé :** `vTaskDelayUntil()` compense automatiquement le temps d'exécution.

1. **Calcul du prochain réveil :** `xLastWakeTime = xLastWakeTime + période`
2. **Indépendant du moment d'appel :** Le réveil est calculé depuis la DERNIÈRE référence, pas depuis maintenant
3. **Rattrapage automatique :** Si on est en retard, réveil immédiat sans perdre la périodicité

#### 4. Comparaison directe des deux méthodes

##### 4.1 Code de test côte à côte

```c
// VERSION A : vTaskDelay() - PROBLÉMATIQUE
void BlinkTask_A(void *pvParameters)
{
    for (;;)
    {
        if(blinkEnabled_flag)
        {
            HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
            vTaskDelay(pdMS_TO_TICKS(500));  // Délai RELATIF
        }
        else
        {
            xSemaphoreTake(xBlinkSemaphore, portMAX_DELAY);
        }
    }
}

// VERSION B : vTaskDelayUntil() - CORRECTE  
void BlinkTask_B(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    for (;;)
    {
        if(blinkEnabled_flag)
        {
            vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(500));  // Délai ABSOLU
            HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
        }
        else
        {
            xSemaphoreTake(xBlinkSemaphore, portMAX_DELAY);
            xLastWakeTime = xTaskGetTickCount();  // Reset référence
        }
    }
}
```

##### 4.2 Résultats attendus

**Test sur 1 heure (7200 cycles) :**

| Méthode | Période théorique | Période réelle | Dérive totale |
|---------|------------------|----------------|---------------|
| `vTaskDelay()` | 500.000 ms | 500.002 ms | 14.4 ms |
| `vTaskDelayUntil()` | 500.000 ms | 500.000 ms | 0.0 ms |

**Observation visuelle :**
- **Version A :** LED clignote de plus en plus lentement
- **Version B :** LED clignote parfaitement régulier

#### 5. Validation expérimentale simple

##### 5.1 Test avec signal GPIO

```c
// Test simple avec pin de debug
void BlinkTask_Test(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    for (;;)
    {
        if(blinkEnabled_flag)
        {
            // Pin haute au début du cycle
            HAL_GPIO_WritePin(TEST_GPIO_Port, TEST_PIN, GPIO_PIN_SET);
            
            #ifdef USE_DELAY_UNTIL
                vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(500));
            #else
                vTaskDelay(pdMS_TO_TICKS(500));
            #endif
            
            HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);  // LED
            
            // Pin basse à la fin
            HAL_GPIO_WritePin(TEST_GPIO_Port, TEST_PIN, GPIO_PIN_RESET);
        }
        else
        {
            xSemaphoreTake(xBlinkSemaphore, portMAX_DELAY);
            #ifdef USE_DELAY_UNTIL
                xLastWakeTime = xTaskGetTickCount();
            #endif
        }
    }
}
```

**Mesure à l'oscilloscope :**
- **Avec vTaskDelay()** : Période entre impulsions augmente progressivement
- **Avec vTaskDelayUntil()** : Période constante de 500.0ms

#### 5. Configuration système pour test optimal

##### 5.1 Paramètres FreeRTOS pour BlinkTask

```c
// Dans FreeRTOSConfig.h - Configuration optimisée pour test de périodicité
#define configTICK_RATE_HZ                  1000    // 1ms de résolution pour 500ms précis
#define configUSE_PREEMPTION                1       // Préemption activée (test réaliste)
#define configUSE_TIME_SLICING              0       // Pas de time slicing
#define configIDLE_SHOULD_YIELD             1       // Yield en idle
#define configUSE_TICKLESS_IDLE             0       // Désactivé pour test
#define configMAX_PRIORITIES                8       // Suffisant pour test

// Configuration spécifique aux interruptions
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 5      // Priorité max pour FreeRTOS
#define configKERNEL_INTERRUPT_PRIORITY     15      // Priorité minimale
```

##### 5.2 Priorités de test pour BlinkTask

```c
// Création des tâches avec priorités stratégiques
void CreateTestTasks(void)
{
    // Tâche de test principale - priorité moyenne
    xTaskCreate(BlinkTask, "BlinkTest", 256, NULL, 
                tskIDLE_PRIORITY + 2, &blinkTaskHandle);
    
    // Tâche perturbatrice - priorité haute (simule préemption)
    xTaskCreate(HighPriorityInterrupter, "Interrupter", 256, NULL, 
                tskIDLE_PRIORITY + 4, NULL);
    
    // Tâche d'analyse - priorité basse (pas d'influence sur test)
    xTaskCreate(BlinkAnalysisTask, "Analysis", 512, NULL, 
                tskIDLE_PRIORITY + 1, NULL);
    
    // Sémaphore pour contrôle BlinkTask
    xBlinkSemaphore = xSemaphoreCreateBinary();
}

// Tâche perturbatrice pour tester la robustesse
void HighPriorityInterrupter(void *pvParameters)
{
    for(;;)
    {
        // Réveil aléatoire toutes les 100-800ms
        vTaskDelay(pdMS_TO_TICKS(100 + (rand() % 700)));
        
        // Charge CPU pendant 20-50ms (simule interruption longue)
        TickType_t start = xTaskGetTickCount();
        while((xTaskGetTickCount() - start) < pdMS_TO_TICKS(20 + (rand() % 30)))
        {
            volatile uint32_t dummy = 0;
            for(int i = 0; i < 10000; i++) dummy += i;
        }
    }
}
```

##### 5.3 Configuration des interruptions de test

```c
// Configuration GPIO pour test avec bouton (déjà présent dans main.c)
void ConfigureTestInterrupts(void)
{
    // Bouton utilisateur sur PA0 - test d'interruption réelle
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    // Priorité d'interruption compatible FreeRTOS
    HAL_NVIC_SetPriority(EXTI0_IRQn, 6, 0);  // Priorité >= configMAX_SYSCALL_INTERRUPT_PRIORITY
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
    
    // Timer pour génération d'interruptions périodiques de test
    ConfigureTestTimer();
}

void ConfigureTestTimer(void)
{
    // TIM3 pour interruptions de test toutes les 137ms (non synchrone avec 500ms)
    htim3.Instance = TIM3;
    htim3.Init.Period = 13699;  // 137ms à 84MHz/84/10
    htim3.Init.Prescaler = 839;
    
    HAL_TIM_Base_Init(&htim3);
    
    HAL_NVIC_SetPriority(TIM3_IRQn, 7, 0);
    HAL_NVIC_EnableIRQ(TIM3_IRQn);
    
    HAL_TIM_Base_Start_IT(&htim3);
}

// Interruption de test - simule charge système réaliste
void TIM3_IRQHandler(void)
{
    if(__HAL_TIM_GET_FLAG(&htim3, TIM_FLAG_UPDATE))
    {
        __HAL_TIM_CLEAR_FLAG(&htim3, TIM_FLAG_UPDATE);
        
        // Charge dans l'interruption (quelques µs)
        volatile uint32_t work = 0;
        for(int i = 0; i < 100; i++) work += i;
        
        // Notification d'une tâche (test d'API from ISR)
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        if(blinkTaskHandle != NULL) {
            // Test sans effet de bord sur BlinkTask
        }
        
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}
```

### Conclusion

L'analyse de la `BlinkTask` dans main.c démontre clairement pourquoi `vTaskDelay()` ne permet pas d'obtenir une tâche purement périodique :

#### Problème de vTaskDelay() :
- **Délai relatif** : Chaque délai commence APRÈS l'exécution du code
- **Accumulation d'erreur** : Le temps d'exécution s'ajoute à chaque cycle  
- **Dérive progressive** : La LED clignote de plus en plus lentement

#### Solution avec vTaskDelayUntil() :
- **Délai absolu** : Les réveils sont programmés à des instants fixes
- **Compensation automatique** : Le temps d'exécution est ignoré dans le calcul
- **Périodicité parfaite** : La LED clignote de façon régulière sur le long terme

**Changement simple dans le code :**
```c
// Remplacer ceci :
vTaskDelay(pdMS_TO_TICKS(500));

// Par cela :
TickType_t xLastWakeTime = xTaskGetTickCount();  // Une seule fois au début
vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(500));  // Dans la boucle
```

Cette modification garantit un clignotement parfaitement régulier de 500ms, indépendamment des variations de charge système ou de préemption.