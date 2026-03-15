#include "button.h"
#include <Arduino.h>

Button::Button(int pin)
{
    _pin = pin;
}

void Button::Init()
{
    pinMode(_pin, INPUT_PULLUP);
}

bool Button::IsPressed()
{
    return digitalRead(_pin) == LOW;
}

int button_scanf()
{
    return digitalRead(12) == LOW;
}