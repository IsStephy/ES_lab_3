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

volatile float processedTemp = 35.0;
volatile bool  alertState    = false;
volatile bool  buttonPressed = false;

/* threshold configuration */

const float threshold  = 35.0;
const float hysteresis = 5.0;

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
        processedTemp = temp;
        xSemaphoreGive(sensorMutex);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(100));
    }
}

/* =========================
   TASK 2 – THRESHOLD CONDITIONING
   ========================= */

void Task_Conditioning(void *pvParameters)
{
    for(;;)
    {
        float temp;

        xSemaphoreTake(sensorMutex, portMAX_DELAY);
        temp = processedTemp;
        xSemaphoreGive(sensorMutex);

        if(!alertState && temp > threshold + hysteresis)
            alertState = true;

        if(alertState && temp < threshold - hysteresis)
            alertState = false;
        
        /* Convert float to int parts (AVR printf doesn't support %f) */
        int tempInt = (int)temp;
        int tempDec = (int)((temp - tempInt) * 10);
        if(tempDec < 0) tempDec = -tempDec;
        
        xSemaphoreTake(lcdMutex, portMAX_DELAY);
        printf("\f\nTemp :%d.%d C\n%s", tempInt, tempDec, alertState ? "ALERT" : "NORMAL");
        xSemaphoreGive(lcdMutex);

        vTaskDelay(pdMS_TO_TICKS(2000));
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
            /* rising edge: show temperature for 2 s */
            xSemaphoreTake(lcdMutex, portMAX_DELAY);
            
            lcd.Clear();
            lcd.SetCursor(0, 0);
            lcd.Print("Button Pressed!");
            lcd.SetCursor(0, 1);
            
            /* Convert temp to string to avoid printf float issues */
            int tempInt = (int)temp;
            int tempDec = (int)((temp - tempInt) * 10);
            if(tempDec < 0) tempDec = -tempDec;
            
            char tempStr[16];
            snprintf(tempStr, sizeof(tempStr), "Temp: %d.%d C", tempInt, tempDec);
            lcd.Print(tempStr);
            
            xSemaphoreGive(lcdMutex);

            vTaskDelay(pdMS_TO_TICKS(200));
        }
        lastPressed = currentPressed;
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(50));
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

    xTaskCreate(Task_Acquisition,  "ACQ",  256, NULL, 2, NULL);
    xTaskCreate(Task_Conditioning, "COND", 128, NULL, 3, NULL);
    xTaskCreate(Task_Display,      "DSP",  256, NULL, 1, NULL);

    vTaskStartScheduler();
}

void loop() {}