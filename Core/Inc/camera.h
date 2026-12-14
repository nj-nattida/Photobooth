/**
  ******************************************************************************
  * @file           : camera.h
  * @brief          : ไดรเวอร์กล้อง OV5640 (I2C config + DCMI parallel)
  *                   ครอบ ST OV5640 driver + glue I2C/GPIO ของบอร์ดนี้
  ******************************************************************************
  */

#ifndef CAMERA_H
#define CAMERA_H

#include <stdint.h>
#include "ov5640.h"    /* ค่า OV5640_MIRROR / OV5640_FLIP ฯลฯ */

/* รีเซ็ตฮาร์ดแวร์กล้อง (PWDN/RESET) ก่อนเริ่มใช้งาน */
void Camera_HardwareReset(void);

/* init กล้องเป็น QQVGA 160x120 RGB565
   คืน 0 = สำเร็จ, ค่าลบ = error (-1 busIO, -2 readID, -3 wrong id, -4 init) */
int32_t Camera_Init(void);

/* chip id ที่อ่านได้ตอน init (0x5640 เมื่อปกติ) */
uint32_t Camera_GetID(void);

/* ปรับ mirror/flip ของกล้อง (เรียกหลัง Camera_Init)
   cfg: OV5640_MIRROR_FLIP_NONE / OV5640_MIRROR / OV5640_FLIP / OV5640_MIRROR_FLIP
   คืน 0 = สำเร็จ, -1 = error */
int32_t Camera_SetMirror(uint32_t cfg);
int32_t Camera_SetContrast(uint32_t level);
/* สแกน I2C bus แล้วพิมพ์อุปกรณ์ที่พบออก UART debug (ใช้ตอน bring-up) */
void I2C_Scan(const char *label);

#endif /* CAMERA_H */
