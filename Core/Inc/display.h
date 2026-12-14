/**
  ******************************************************************************
  * @file           : display.h
  * @brief          : ฟังก์ชันวาดภาพลงจอ ILI9341 ที่ใช้ SPI โดยตรง
  *                   (วาดภาพกล้อง/รูป, นับถอยหลัง) — primitive ล้วน ไม่ยุ่ง state
  ******************************************************************************
  */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

/* วาดภาพ RGB565 ขนาด w x h แบบขยาย 2 เท่า (nearest) ที่พิกัด (x,y) */
void TFT_DrawCamera(uint16_t x, uint16_t y,
                    uint16_t w, uint16_t h, uint16_t *px);

/* วาดภาพกล้อง (CAM_WIDTH x CAM_HEIGHT) สเกลลงเป็น out_w x out_h ที่ (x,y) */
void TFT_DrawCamera_Scaled(uint16_t x, uint16_t y,
                           uint16_t out_w, uint16_t out_h,
                           uint16_t *px);

/* วาดตัวเลขนับถอยหลังมุมขวาบน */
void TFT_DrawCountdown(uint8_t n);

/* วาดภาพ (ข้อมูล RGB565 big-endian เรียงเป็นไบต์) ที่พิกัด (x,y) ขนาด w x h */
void ILI9341_Draw_Image_At(const uint8_t *img, uint16_t x, uint16_t y,
                           uint16_t w, uint16_t h);

#endif /* DISPLAY_H */
