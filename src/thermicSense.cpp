#include "thermicSense.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

/* thermistor constants */

const float seriesResistor = 10000.0;
const float nominalResistance = 10000.0;
const float nominalTemperature = 25.0;
const float betaCoefficient = 3950.0;

ThermicSense::ThermicSense(int pin)
{
    _pin = pin;
}

void ThermicSense::Init()
{
}

/* convert raw ADC to Celsius */

float ThermicSense::ConvertToTemperature(int adc)
{
    /* Safety check: if ADC is 0 or too low, return default temp */
    if(adc <= 0 || adc >= 1023)
    {
        return 25.0;  /* Return default room temperature */
    }
    
    /* Inverted formula: higher ADC = higher temp (Wokwi NTC module behavior) */
    float resistance = seriesResistor * (float)adc / (1023.0 - adc);

    float temperature = resistance / nominalResistance;
    temperature = log(temperature);
    temperature /= betaCoefficient;
    temperature += 1.0 / (nominalTemperature + 273.15);
    temperature = 1.0 / temperature;
    temperature -= 273.15;

    return temperature;
}