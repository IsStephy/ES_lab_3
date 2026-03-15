#ifndef MAP_H
#define MAP_H

#include <Arduino.h>
#include "button.h"
#include "thermicSense.h"
#include "lcd.h"

/* initialize hardware mapping */
void MAP_Init(Button* btn, ThermicSense* sensor, Lcd* lcd);

/* stdio redirection */
int _write(int file, char *ptr, int len);
int _read(int file, char *ptr, int len);

#endif