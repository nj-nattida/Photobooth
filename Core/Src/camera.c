/**
  ******************************************************************************
  * @file           : camera.c
  * @brief          : ไดรเวอร์กล้อง OV5640 (ย้ายมาจาก main.c)
  ******************************************************************************
  */

#include "camera.h"
#include "app_config.h"
#include "ov5640.h"
#include "ov5640_reg.h"
#include "i2c.h"
#include "usart.h"
#include "main.h"      /* CAM_PWDN_*/CAM_RST_* pins */
#include <string.h>
#include <stdio.h>

static OV5640_Object_t Camera;
static uint32_t camera_id = 0;

/* ================== glue I2C ให้ ST OV5640 driver ================== */
static int32_t CAM_IO_Init(void)
{
    return 0;
}

static int32_t CAM_IO_DeInit(void)
{
    return 0;
}

static void CAM_I2C_Recover(void)
{
    HAL_I2C_DeInit(&hi2c1);
    MX_I2C1_Init();
    HAL_Delay(2);
}

static int32_t CAM_IO_WriteReg(uint16_t DevAddr, uint16_t Reg, uint8_t *pData, uint16_t Length)
{
    HAL_StatusTypeDef st = HAL_I2C_Mem_Write(&hi2c1, DevAddr, Reg,
                                             I2C_MEMADD_SIZE_16BIT, pData, Length, 100);
    if (st != HAL_OK)
    {
        char b[64];
        snprintf(b, sizeof(b), "WR FAIL reg=0x%04X st=%d err=0x%lX\r\n",
                 Reg, st, hi2c1.ErrorCode);
        HAL_UART_Transmit(&huart3, (uint8_t *)b, strlen(b), 1000);
        return -1;
    }
    return 0;
}

static int32_t CAM_IO_ReadReg(uint16_t DevAddr, uint16_t Reg, uint8_t *pData, uint16_t Length)
{
    for (int i = 0; i < 5; i++)
    {
        if (HAL_I2C_Mem_Read(&hi2c1, DevAddr, Reg, I2C_MEMADD_SIZE_16BIT,
                             pData, Length, 100) == HAL_OK)
        {
            return 0;
        }
        CAM_I2C_Recover();
    }
    return -1;
}

static int32_t CAM_IO_GetTick(void)
{
    return (int32_t)HAL_GetTick();
}

/* ================== bring-up ================== */
void Camera_HardwareReset(void)
{
    /*
     * This module (measured):
     * PWDN  = HIGH -> camera active
     * RESET = LOW  -> camera running, HIGH -> reset
     */
    HAL_GPIO_WritePin(CAM_PWDN_GPIO_Port, CAM_PWDN_Pin, GPIO_PIN_SET);

    /* Pulse reset: assert (HIGH), then release (LOW) */
    HAL_GPIO_WritePin(CAM_RST_GPIO_Port, CAM_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(CAM_RST_GPIO_Port, CAM_RST_Pin, GPIO_PIN_RESET);

    HAL_Delay(50);   /* let the sensor start with XCLK running */
}

int32_t Camera_Init(void)
{
    OV5640_IO_t io;

    io.Init     = CAM_IO_Init;
    io.DeInit   = CAM_IO_DeInit;
    io.Address  = OV5640_ADDR;
    io.WriteReg = CAM_IO_WriteReg;
    io.ReadReg  = CAM_IO_ReadReg;
    io.GetTick  = CAM_IO_GetTick;

    Camera.Mode = PARALLEL_MODE;

    /* Connect STM32 I2C callbacks to ST OV5640 driver */
    if (OV5640_RegisterBusIO(&Camera, &io) != OV5640_OK)
    {
        return -1;
    }

    /* Read chip ID */
    if (OV5640_ReadID(&Camera, (uint32_t *)&camera_id) != OV5640_OK)
    {
        return -2;
    }

    if (camera_id != 0x5640)
    {
        return -3;
    }

    /* Start with QQVGA 160x120 RGB565 */
    if (OV5640_Init(&Camera, OV5640_R160x120, OV5640_RGB565) != OV5640_OK)
    {
        return -4;
    }

    return 0;
}

uint32_t Camera_GetID(void)
{
    return camera_id;
}

/* ปรับ mirror/flip ของกล้องผ่าน I2C
   cfg: OV5640_MIRROR_FLIP_NONE / OV5640_MIRROR / OV5640_FLIP / OV5640_MIRROR_FLIP
   คืน 0 = สำเร็จ */
int32_t Camera_SetMirror(uint32_t cfg)
{
    return (OV5640_MirrorFlipConfig(&Camera, cfg) == OV5640_OK) ? 0 : -1;
}

int32_t Camera_SetContrast(uint32_t level)
{
    return (OV5640_SetContrast(&Camera, level) == OV5640_OK) ? 0 : -1;
}

void I2C_Scan(const char *label)
{
    char buf[48];
    uint8_t found = 0;

    snprintf(buf, sizeof(buf), "[%s]\r\n", label);
    HAL_UART_Transmit(&huart3, (uint8_t *)buf, strlen(buf), 1000);

    for (uint8_t a = 1; a < 128; a++)
    {
        if (HAL_I2C_IsDeviceReady(&hi2c1, a << 1, 2, 10) == HAL_OK)
        {
            snprintf(buf, sizeof(buf), "FOUND: 0x%02X\r\n", a);
            HAL_UART_Transmit(&huart3, (uint8_t *)buf, strlen(buf), 1000);
            found++;
        }
    }

    if (!found)
    {
        HAL_UART_Transmit(&huart3, (uint8_t *)"none\r\n", 6, 1000);
    }
}
