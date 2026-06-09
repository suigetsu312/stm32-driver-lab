#ifndef LCD1602_H
#define LCD1602_H

#include "stm32f1xx_hal.h"

/*
@brief LCD1602 pin definitions

RS : Register Select decides whether the data is command (0) or character (1)
RW : Read/Write decides whether the data is being read from (1) or written to (0) the LCD
EN : Enable pin is used to latch the data into the LCD. A high-to-low transition on 
        this pin will cause the LCD to read the data present on the data pins.
BL : Backlight control pin. Setting this pin high will turn on the backlight, while setting it low will turn it off.

D4-D7 : These are the data pins used to send data to the LCD. 
        In 4-bit mode, only these four pins are used to send data, 
        and the LCD will internally latch the data until all 8 bits have been received. 
        The data is sent in two parts: 
            first the higher nibble (D7-D4) is sent, followed by the lower nibble (D3-D0).
 */

#define LCD1602_RS 0x01  
#define LCD1602_RW 0x02  
#define LCD1602_EN 0x04  
#define LCD1602_BL 0x08  

#define LCD1602_D4 0x10  
#define LCD1602_D5 0x20  
#define LCD1602_D6 0x40  
#define LCD1602_D7 0x80  


#define LCD1602_ADDRESS (0x27 << 1)
#define LCD1602_DATA_MASK (LCD1602_D4 | LCD1602_D5 | LCD1602_D6 | LCD1602_D7)
typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t address;      // I2C 7-bit address, e.g. 0x27 or 0x3F
    uint8_t backlight;    // LCD_BL or 0x00
} LCD1602_HandleTypeDef;




static HAL_StatusTypeDef LCD1602_WriteExpander(
    LCD1602_HandleTypeDef *lcd,
    uint8_t value
);

static HAL_StatusTypeDef LCD1602_WriteNibble(
    LCD1602_HandleTypeDef *lcd,
    uint8_t nibble_with_control
);

static HAL_StatusTypeDef LCD1602_Send(
    LCD1602_HandleTypeDef *lcd,
    uint8_t value,
    uint8_t mode
);

HAL_StatusTypeDef LCD1602_Command(
    LCD1602_HandleTypeDef *lcd,
    uint8_t command
);

HAL_StatusTypeDef LCD1602_Data(
    LCD1602_HandleTypeDef *lcd,
    uint8_t data
);

HAL_StatusTypeDef LCD1602_SetCursor(
    LCD1602_HandleTypeDef *lcd,
    uint8_t row,
    uint8_t col
);

HAL_StatusTypeDef LCD1602_Print(
    LCD1602_HandleTypeDef *lcd,
    const char *str
);

HAL_StatusTypeDef LCD1602_Clear(
    LCD1602_HandleTypeDef *lcd
);

HAL_StatusTypeDef LCD1602_Init(LCD1602_HandleTypeDef *lcd, I2C_HandleTypeDef *hi2c);

#endif
