#include "map.h"
#include <stdio.h>
#include <string.h>

/* hardware pointers */

static Button*       mapButton = NULL;
static ThermicSense* mapSensor = NULL;
static Lcd*          mapLcd    = NULL;

/* LCD cursor state */

static int lcdCol = 0;
static int lcdRow = 0;

/* Forward declarations for stdio functions */
static int uart_putchar(char c, FILE *stream);
static int uart_getchar(FILE *stream);

/* Create FILE streams for stdout and stdin */
static FILE uartout = {0};
static FILE uartin = {0};

/* initialization */

void MAP_Init(Button* btn, ThermicSense* sensor, Lcd* lcd)
{
    mapButton = btn;
    mapSensor = sensor;
    mapLcd    = lcd;
    
    /* Set up stdout for printf */
    fdev_setup_stream(&uartout, uart_putchar, NULL, _FDEV_SETUP_WRITE);
    stdout = &uartout;
    
    /* Set up stdin for scanf */
    fdev_setup_stream(&uartin, NULL, uart_getchar, _FDEV_SETUP_READ);
    stdin = &uartin;
}

/* uart_putchar: called by printf via stdout
   Serial receives a clean readable line (controls replaced)
   LCD receives full control sequence:
     '\f'  -> Clear, cursor (0,0)
     '\n'  -> cursor to row 1, col 0
     other -> print character
*/

static int uart_putchar(char c, FILE *stream)
{
    /* Serial: send printable chars; replace \f with nothing,
       replace \n with actual \r\n so terminal shows new line */
    if(c == '\f')
    {
        /* skip - don't send form feed to terminal */
    }
    else if(c == '\n')
    {
        Serial.write('\r');
        Serial.write('\n');
    }
    else
    {
        Serial.write(c);
    }

    /* LCD: full control handling */
    if(mapLcd != NULL)
    {
        if(c == '\f')
        {
            mapLcd->Clear();
            delay(5);  /* wait for I2C clear to complete before writing */
            lcdRow = 0;
            lcdCol = 0;
            mapLcd->SetCursor(0, 0);
        }
        else if(c == '\n')
        {
            lcdRow++;
            if(lcdRow > 1) lcdRow = 0;
            lcdCol = 0;
            mapLcd->SetCursor(0, lcdRow);
        }
        else
        {
            char s[2] = {c, '\0'};
            mapLcd->Print(s);
            lcdCol++;
        }
    }

    return 0;
}

/* uart_getchar: called by scanf via stdin
   analogRead(A0) sampled, formatted as "NNN\n",
   fed back one byte at a time for scanf to parse
*/

static char inputBuffer[16];
static int  bufferIndex = 0;
static int  bufferPos   = 0;

static int uart_getchar(FILE *stream)
{
    /* return buffered bytes if still available */
    if(bufferPos < bufferIndex)
    {
        return (unsigned char)inputBuffer[bufferPos++];
    }

    /* buffer exhausted – sample sensor and refill */
    bufferPos   = 0;
    int value   = analogRead(A0);
    bufferIndex = snprintf(inputBuffer, sizeof(inputBuffer), "%d\n", value);

    if(bufferIndex > 0)
    {
        return (unsigned char)inputBuffer[bufferPos++];
    }

    return _FDEV_EOF;
}