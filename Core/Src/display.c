/**
  ******************************************************************************
  * @file           : display.c
  * @brief          : ฟังก์ชันวาดภาพลงจอ ILI9341 (ย้ายมาจาก main.c)
  ******************************************************************************
  */

#include "display.h"
#include "app_config.h"
#include "main.h"     /* CS_Pin/CS_GPIO_Port, DC_Pin/DC_GPIO_Port */
#include "spi.h"      /* hspi5 (HSPI_INSTANCE) */
#include "ILI9341_STM32_Driver.h"
#include "ILI9341_GFX.h"
#include <string.h>
#include <stdio.h>

/* แปลงพิกเซล RGB565 (host byte order) -> เฉดเทา RGB565 พร้อมปรับคอนทราสต์
   ให้ภาพคมขึ้น: Y = (R*77 + G*150 + B*29) >> 8 แล้วปรับ brightness/contrast */
static inline uint16_t RGB565_ToGray(uint16_t c)
{
    uint8_t r = (c >> 11) & 0x1F;
    uint8_t g = (c >> 5)  & 0x3F;
    uint8_t b =  c        & 0x1F;

    /* ขยายเป็น 0..255 เพื่อถ่วงน้ำหนักให้ถูกสัดส่วน */
    uint8_t r8 = (r << 3) | (r >> 2);
    uint8_t g8 = (g << 2) | (g >> 4);
    uint8_t b8 = (b << 3) | (b >> 2);

    int32_t y = (r8 * 77 + g8 * 150 + b8 * 29) >> 8;

    /* brightness ก่อน */
    y += DISP_BRIGHTNESS;

    /* contrast รอบจุดกลาง 128 */
    y = ((y - 128) * DISP_CONTRAST_X100) / 100 + 128;

    if (y < 0)   y = 0;
    if (y > 255) y = 255;

    /* ยุบกลับเป็น RGB565 ด้วยค่าเทาเดียวกันทุกช่อง */
    uint16_t y5 = (uint16_t)y >> 3;   /* 5-bit */
    uint16_t y6 = (uint16_t)y >> 2;   /* 6-bit */
    return (uint16_t)((y5 << 11) | (y6 << 5) | y5);
}

void TFT_DrawCamera(uint16_t x, uint16_t y,
                    uint16_t w, uint16_t h, uint16_t *px)
{
    static uint16_t line[CAM_WIDTH * 2];
    ILI9341_Set_Address(x, y, x + w * 2 - 1, y + h * 2 - 1);

    HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET);

    for (uint16_t row = 0; row < h; row++)
    {
        for (uint16_t col = 0; col < w; col++)
        {
            uint16_t p = __REV16(RGB565_ToGray(px[row * w + col]));
            line[2 * col]     = p;
            line[2 * col + 1] = p;
        }

        HAL_SPI_Transmit(HSPI_INSTANCE, (uint8_t *)line, w * 4, 1000);
        HAL_SPI_Transmit(HSPI_INSTANCE, (uint8_t *)line, w * 4, 1000);
    }

    HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);
}

void TFT_DrawCamera_Scaled(uint16_t x, uint16_t y,
                           uint16_t out_w, uint16_t out_h,
                           uint16_t *px)
{
    static uint16_t line[PHOTO_W];

    ILI9341_Set_Address(x, y, x + out_w - 1, y + out_h - 1);

    HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET);

    for (uint16_t row = 0; row < out_h; row++)
    {
        uint16_t src_row = ((uint32_t)row * CAM_HEIGHT) / out_h;

        for (uint16_t col = 0; col < out_w; col++)
        {
            uint16_t src_col = ((uint32_t)col * CAM_WIDTH) / out_w;
            line[col] = __REV16(RGB565_ToGray(px[src_row * CAM_WIDTH + src_col]));
        }

        HAL_SPI_Transmit(HSPI_INSTANCE, (uint8_t *)line, out_w * 2, 1000);
    }

    HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);
}

void TFT_DrawCountdown(uint8_t n)
{
    char text[4];
    snprintf(text, sizeof(text), "%u", n);

    const uint16_t box_w  = 35;
    const uint16_t box_h  = 40;
    const uint16_t margin = 0;
    const uint8_t  scale  = 3;
    const uint16_t char_w = 6 * scale;

    uint16_t x1 = LCD_W - margin - 1;      // 319
    uint16_t x0 = x1 - box_w + 1;          // 285

    ILI9341_Draw_Filled_Rectangle_Coord(x0, 0, x1, box_h - 1, 0xF800);

    uint16_t text_w = strlen(text) * char_w;
    uint16_t tx = x0 + ((box_w - text_w) / 2);

    ILI9341_Draw_Text(text, tx, 5, 0xFFFF, scale, 0xF800);
}

void ILI9341_Draw_Image_At(const uint8_t *img, uint16_t x, uint16_t y,
                           uint16_t w, uint16_t h)
{
    uint32_t i = 0;
    for (uint16_t row = 0; row < h; row++) {
        for (uint16_t col = 0; col < w; col++) {
            uint16_t colour = (img[i] << 8) | img[i + 1];
            ILI9341_Draw_Pixel(x + col, y + row, colour);
            i += 2;
        }
    }
}
