#include <Arduino.h>
#include <Arduino_FreeRTOS.h>
#include <semphr.h>

#include "lcd.h"
#include "button.h"
#include "thermicSense.h"
#include "map.h"

/* hardware objects */

Lcd lcd(0x27, 16, 2);
Button button(12);
ThermicSense sensor(A0);

/* mutexes */

SemaphoreHandle_t sensorMutex;
SemaphoreHandle_t lcdMutex;

/* shared variables */

volatile float rawTemp       = 35.0;   // raw temperature from sensor
volatile float processedTemp = 35.0;   // conditioned temperature
volatile bool  alertState    = false;
volatile bool  buttonPressed = false;

/* signal conditioning configuration */

const float TEMP_MIN = 10.0;      // saturation lower bound
const float TEMP_MAX = 50.0;    // saturation upper bound

#define MEDIAN_WINDOW_SIZE 5     // median filter window size
#define EMA_ALPHA 0.3f           // weighted average coefficient (0 < alpha <= 1)

/* =========================
   TASK 1 – SENSOR ACQUISITION
   scanf -> _read -> analogRead(A0) -> "NNN\n" -> parsed int
   ========================= */

void Task_Acquisition(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for(;;)
    {
        int raw = 0;

        scanf("%d", &raw);

        float temp = sensor.ConvertToTemperature(raw);

        xSemaphoreTake(sensorMutex, portMAX_DELAY);
        rawTemp = temp;  // store raw value for conditioning task
        xSemaphoreGive(sensorMutex);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(100));
    }
}

/* =========================
   TASK 2 – SIGNAL CONDITIONING
   Applies: saturation, median filter, weighted average (EMA)
   ========================= */

// Helper function: saturate value to [min, max] range
float saturate(float value, float minVal, float maxVal)
{
    if(value < minVal) return minVal;
    if(value > maxVal) return maxVal;
    return value;
}

// Helper function: sort array for median calculation
void bubbleSort(float arr[], int n)
{
    for(int i = 0; i < n - 1; i++)
    {
        for(int j = 0; j < n - i - 1; j++)
        {
            if(arr[j] > arr[j + 1])
            {
                float temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

// Helper function: calculate median of array
float medianFilter(float buffer[], int size)
{
    float sorted[MEDIAN_WINDOW_SIZE];
    for(int i = 0; i < size; i++)
        sorted[i] = buffer[i];
    
    bubbleSort(sorted, size);
    
    return sorted[size / 2];  // return middle element
}

void Task_Conditioning(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    // Circular buffer for median filter
    float medianBuffer[MEDIAN_WINDOW_SIZE];
    int bufferIndex = 0;
    bool bufferFull = false;
    
    // EMA state
    float emaValue = 35.0;
    bool  emaInitialized = false;

    for(;;)
    {
        float temp;

        // 1. Read raw value
        xSemaphoreTake(sensorMutex, portMAX_DELAY);
        temp = rawTemp;
        xSemaphoreGive(sensorMutex);

        // 2. Apply saturation (clamp to valid range)
        temp = saturate(temp, TEMP_MIN, TEMP_MAX);

        // 3. Apply median filter (salt & pepper noise removal)
        medianBuffer[bufferIndex] = temp;
        bufferIndex = (bufferIndex + 1) % MEDIAN_WINDOW_SIZE;
        if(bufferIndex == 0) bufferFull = true;
        
        int currentSize = bufferFull ? MEDIAN_WINDOW_SIZE : bufferIndex;
        if(currentSize > 0)
        {
            temp = medianFilter(medianBuffer, currentSize);
        }

        // 4. Apply weighted average (Exponential Moving Average)
        if(!emaInitialized)
        {
            emaValue = temp;
            emaInitialized = true;
        }
        else
        {
            emaValue = EMA_ALPHA * temp + (1.0f - EMA_ALPHA) * emaValue;
        }
        temp = emaValue;

        // 5. Store conditioned value
        xSemaphoreTake(sensorMutex, portMAX_DELAY);
        processedTemp = temp;
        xSemaphoreGive(sensorMutex);
        
        // Display conditioned temperature
        int tempInt = (int)temp;
        int tempDec = (int)((temp - tempInt) * 10);
        if(tempDec < 0) tempDec = -tempDec;
        
        xSemaphoreTake(lcdMutex, portMAX_DELAY);
        printf("\f\nTemp :%d.%d C\n%s", tempInt, tempDec, "CONDITIONED");
        xSemaphoreGive(lcdMutex);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));  // derived frequency
    }
}

/* =========================
   TASK 3 – DISPLAY + BUTTON HANDLER
   printf -> _write -> LCD + Serial
   '\f'  clears LCD, homes cursor to (0,0)
   '\n'  moves cursor to row 1
   on button press: show temperature for 2 s
   otherwise: show temp + alert status
   ========================= */

void Task_Display(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    bool lastPressed = false;

    for(;;)
    {
        bool currentPressed = button.IsPressed();
        float temp;

        xSemaphoreTake(sensorMutex, portMAX_DELAY);
        temp = processedTemp;
        xSemaphoreGive(sensorMutex);

        if(currentPressed && !lastPressed)
        {
            /* rising edge: show temperature for  s */
            int tempInt = (int)temp;
            int tempDec = (int)((temp - tempInt) * 10);
            if(tempDec < 0) tempDec = -tempDec;
            
            xSemaphoreTake(lcdMutex, portMAX_DELAY);
            printf("\f\nButton Pressed!\nTemp: %d.%d C", tempInt, tempDec);
            xSemaphoreGive(lcdMutex);

            vTaskDelay(pdMS_TO_TICKS(3000));
            xLastWakeTime = xTaskGetTickCount();
            lastPressed = button.IsPressed();  // re-read after delay
            continue;
        }
        lastPressed = currentPressed;
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(20));
    }
}

/* =========================
   SETUP
   ========================= */

void setup()
{
    Serial.begin(9600);

    lcd.Init();
    button.Init();
    sensor.Init();

    MAP_Init(&button, &sensor, &lcd);

    sensorMutex = xSemaphoreCreateMutex();
    lcdMutex    = xSemaphoreCreateMutex();

    xTaskCreate(Task_Acquisition,  "ACQ",  256, NULL, 1, NULL);
    xTaskCreate(Task_Conditioning, "COND", 256, NULL, 2, NULL);
    xTaskCreate(Task_Display,      "DSP",  256, NULL, 3, NULL);

    vTaskStartScheduler();
}

void loop() {}