#include "LCD1602.h"

HAL_StatusTypeDef LCD1602_Init(
    LCD1602_HandleTypeDef *lcd,
    I2C_HandleTypeDef *hi2c
) {
    HAL_StatusTypeDef status;

    lcd->hi2c = hi2c;
    lcd->address = LCD1602_ADDRESS;      // 建議存 7-bit address, e.g. 0x27
    lcd->backlight = LCD1602_BL;

    HAL_Delay(50);

    // 1. Force LCD into 4-bit mode
    status = LCD1602_WriteNibble(lcd, 0x30);
    if (status != HAL_OK) return status;
    HAL_Delay(5);

    status = LCD1602_WriteNibble(lcd, 0x30);
    if (status != HAL_OK) return status;
    HAL_Delay(5);

    status = LCD1602_WriteNibble(lcd, 0x30);
    if (status != HAL_OK) return status;
    HAL_Delay(1);

    status = LCD1602_WriteNibble(lcd, 0x20);
    if (status != HAL_OK) return status;
    HAL_Delay(1);

    // 2. Normal 4-bit commands
    status = LCD1602_Command(lcd, 0x28); // 4-bit, 2-line, 5x8 font
    if (status != HAL_OK) return status;

    status = LCD1602_Command(lcd, 0x08); // display off
    if (status != HAL_OK) return status;

    status = LCD1602_Command(lcd, 0x01); // clear display
    if (status != HAL_OK) return status;

    status = LCD1602_Command(lcd, 0x06); // entry mode
    if (status != HAL_OK) return status;

    status = LCD1602_Command(lcd, 0x0C); // display on
    if (status != HAL_OK) return status;

    return HAL_OK;
}

static HAL_StatusTypeDef LCD1602_WriteExpander(
    LCD1602_HandleTypeDef *lcd,
    uint8_t value
) {
    return HAL_I2C_Master_Transmit(
        lcd->hi2c,
        lcd->address,
        &value,
        1,
        HAL_MAX_DELAY
    );
}

static HAL_StatusTypeDef LCD1602_WriteNibble(
    LCD1602_HandleTypeDef *lcd,
    uint8_t nibble_with_control
) {
    HAL_StatusTypeDef status;

    uint8_t value = nibble_with_control | lcd->backlight;

    status = LCD1602_WriteExpander(lcd, value | LCD1602_EN);
    if (status != HAL_OK) {
        return status;
    }

    HAL_Delay(1);

    status = LCD1602_WriteExpander(lcd, value & ~LCD1602_EN);
    if (status != HAL_OK) {
        return status;
    }

    HAL_Delay(1);

    return HAL_OK;
}

static HAL_StatusTypeDef LCD1602_Send(
    LCD1602_HandleTypeDef *lcd,
    uint8_t value,
    uint8_t mode
) {
    HAL_StatusTypeDef status;

    uint8_t high = value & LCD1602_DATA_MASK;
    uint8_t low  = (value << 4) & LCD1602_DATA_MASK;

    status = LCD1602_WriteNibble(lcd, high | mode);
    if (status != HAL_OK) {
        return status;
    }

    status = LCD1602_WriteNibble(lcd, low | mode);
    if (status != HAL_OK) {
        return status;
    }

    return HAL_OK;
}

HAL_StatusTypeDef LCD1602_Command(
    LCD1602_HandleTypeDef *lcd,
    uint8_t command
) {
    HAL_StatusTypeDef status;

    status = LCD1602_Send(lcd, command, 0x00);
    if (status != HAL_OK) {
        return status;
    }

    if (command == 0x01 || command == 0x02) {
        HAL_Delay(2);
    } else {
        HAL_Delay(1);
    }

    return HAL_OK;
}

HAL_StatusTypeDef LCD1602_Data(
    LCD1602_HandleTypeDef *lcd,
    uint8_t data
) {
    HAL_StatusTypeDef status;

    status = LCD1602_Send(lcd, data, LCD1602_RS);
    if (status != HAL_OK) {
        return status;
    }

    HAL_Delay(1);

    return HAL_OK;
}

HAL_StatusTypeDef LCD1602_SetCursor(
    LCD1602_HandleTypeDef *lcd,
    uint8_t row,
    uint8_t col
) {
    static const uint8_t row_offsets[] = {
        0x00,  // row 0
        0x40   // row 1
    };

    if (row > 1) {
        row = 1;
    }

    if (col > 15) {
        col = 15;
    }

    return LCD1602_Command(
        lcd,
        0x80 | (row_offsets[row] + col)
    );
}

HAL_StatusTypeDef LCD1602_Print(
    LCD1602_HandleTypeDef *lcd,
    const char *str
) {
    HAL_StatusTypeDef status;

    while (*str != '\0') {
        status = LCD1602_Data(lcd, (uint8_t)*str);
        if (status != HAL_OK) {
            return status;
        }

        str++;
    }

    return HAL_OK;
}

HAL_StatusTypeDef LCD1602_Clear(
    LCD1602_HandleTypeDef *lcd
) {
    return LCD1602_Command(lcd, 0x01);
}