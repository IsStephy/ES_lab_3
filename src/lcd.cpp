#include "lcd.h"
#include <Arduino.h>
#include <stdio.h>

Lcd* globalLcd = NULL;

Lcd::Lcd(uint8_t addr, uint8_t cols, uint8_t rows) : lcd(addr, cols, rows) {}

void Lcd::Init()
{
    lcd.init();
    lcd.backlight();
    globalLcd = this;
}

void Lcd::Clear()
{
    lcd.clear();
}

void Lcd::SetCursor(uint8_t col, uint8_t row)
{
    lcd.setCursor(col,row);
}

void Lcd::Print(const char* text)
{
    lcd.print(text);
}