#ifndef LCD_H
#define LCD_H

#include <LiquidCrystal_I2C.h>

class Lcd {
public:
    Lcd(uint8_t addr, uint8_t cols, uint8_t rows);

    void Init();
    void Clear();
    void SetCursor(uint8_t col, uint8_t row);
    void Print(const char* text);

private:
    LiquidCrystal_I2C lcd;
};

extern Lcd* globalLcd;

#endif