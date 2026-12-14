/**
  ******************************************************************************
  * @file           : printer.c
  * @brief          : เครื่องพิมพ์ความร้อน ESC/POS บน USART2 (ย้ายมาจาก main.c)
  ******************************************************************************
  */

#include "printer.h"
#include "app_config.h"
#include "applog.h"
#include "buzzer.h"
#include "usart.h"
#include <string.h>
#include <math.h>

/* ================== สถานะ handshake (ใช้ร่วมกับ ISR) ================== */
typedef enum { PRN_IDLE, PRN_WAIT_REPLY, PRN_DONE, PRN_TIMEOUT } PrnState;

static volatile PrnState prn_state = PRN_IDLE;
static volatile uint8_t  prn_reply = 0;
static uint32_t prn_t0;

/* ขนาดช่องรูปของเฟรมที่กำลังพิมพ์ (แชร์ระหว่าง PrintStrip กับ MyPhotoDot) */
static uint16_t cur_ph_w, cur_ph_h;

static uint8_t print_lut[256];          /* gray -> corrected gray (dot gain compensation) */
static uint8_t print_lut_ready = 0;

/* ================== UART interrupt callbacks ================== */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2 && prn_state == PRN_WAIT_REPLY)
        prn_state = PRN_DONE;
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2 && prn_state == PRN_WAIT_REPLY)
        HAL_UART_Receive_IT(&huart2, (uint8_t *)&prn_reply, 1);
}

/* ================== สถานะการพิมพ์ ================== */
uint8_t Printer_CheckDone(void)
{
    if (prn_state == PRN_WAIT_REPLY &&
        (HAL_GetTick() - prn_t0) > PRN_TIMEOUT_MS)
    {
        HAL_UART_AbortReceive_IT(&huart2);
        prn_state = PRN_TIMEOUT;
    }
    return (prn_state == PRN_DONE || prn_state == PRN_TIMEOUT);
}

void Printer_GetResult(uint8_t *timed_out, uint8_t *reply, uint32_t *elapsed_ms)
{
    if (timed_out)  *timed_out  = (prn_state == PRN_TIMEOUT) ? 1 : 0;
    if (reply)      *reply      = prn_reply;
    if (elapsed_ms) *elapsed_ms = HAL_GetTick() - prn_t0;
    prn_state = PRN_IDLE;
}

/* ส่งคำสั่ง 1 ครั้ง แล้วรอ 1 ไบต์ตอบ คืน 0xFFFF ถ้าไม่ตอบ */
static uint16_t Printer_Query(const uint8_t *cmd, uint16_t len)
{
    uint8_t d, r;
    while (HAL_UART_Receive(&huart2, &d, 1, 2) == HAL_OK) { }   /* ล้างไบต์ค้าง */
    HAL_UART_Transmit(&huart2, (uint8_t *)cmd, len, 100);
    if (HAL_UART_Receive(&huart2, &r, 1, 500) != HAL_OK) return 0xFFFF;
    return r;
}

void Printer_ReportStatus(void)
{
    /* ระหว่างรอ GS r อยู่ ห้ามแตะ USART2 เพราะ interrupt กำลังรับอยู่ */
    if (prn_state == PRN_WAIT_REPLY) {
        Log3("PRN: printing/waiting reply, %lu ms\r\n",
             (unsigned long)(HAL_GetTick() - prn_t0));
        return;
    }

    const uint8_t q1[] = {0x1B, 0x76, 0x00};   /* ESC v 0 */
    const uint8_t q2[] = {0x1D, 0x72, 0x01};   /* GS r 1  */

    uint16_t a = Printer_Query(q1, 3);
    if (a == 0xFFFF) {
        Log3("PRN: no reply (check wiring / baud / power)\r\n");
        return;
    }
    Log3("PRN ESC v = 0x%02X  conn=%d nopaper=%d volt>9.5V=%d temp>60C=%d\r\n",
         a, !!(a & 0x01), !!(a & 0x04), !!(a & 0x08), !!(a & 0x40));

    uint16_t g = Printer_Query(q2, 3);
    if (g == 0xFFFF) Log3("PRN GS r 1: no reply\r\n");
    else             Log3("PRN GS r 1 = 0x%02X  (%s)\r\n", g,
                          (g & 0x0C) ? "NO PAPER" : "paper OK");
}

void Printer_Test(void)
{
    const uint8_t init[]   = {0x1B, 0x40};         /* ESC @    */
    const uint8_t q_esc_v[] = {0x1B, 0x76, 0x00};  /* ESC v 0  */
    const uint8_t q_gs_r[]  = {0x1D, 0x72, 0x01};  /* GS r 1   */
    const uint8_t feed[]   = {0x1B, 0x64, 0x05};   /* ESC d 5  */
    const char *txt = "Hello STM32\r\n";
    uint8_t d;

    Log3("=== Printer_Test ===\r\n");
    HAL_UART_AbortReceive_IT(&huart2);
    prn_state = PRN_IDLE;

    /* [1] สถานะก่อนพิมพ์ */
    HAL_UART_Transmit(&huart2, (uint8_t *)init, 2, 100);
    HAL_Delay(100);
    uint16_t a = Printer_Query(q_esc_v, 3);
    if (a == 0xFFFF)
        Log3("[1] ESC v : NO REPLY\r\n");
    else
        Log3("[1] ESC v = 0x%02X conn=%d nopaper=%d volt>9.5V=%d temp>60C=%d\r\n",
             a, !!(a & 0x01), !!(a & 0x04), !!(a & 0x08), !!(a & 0x40));

    /* [2] พิมพ์ข้อความ + feed 5 บรรทัด */
    HAL_UART_Transmit(&huart2, (uint8_t *)txt, strlen(txt), 1000);
    HAL_UART_Transmit(&huart2, (uint8_t *)feed, 3, 100);
    Log3("[2] data sent\r\n");

    /* [3] ถาม GS r 1 ทันที แล้วรอไบต์ตอบทาง interrupt */
    while (HAL_UART_Receive(&huart2, &d, 1, 2) == HAL_OK) { }   /* ล้างไบต์ค้าง */
    prn_state = PRN_WAIT_REPLY;
    prn_t0 = HAL_GetTick();
    HAL_UART_Receive_IT(&huart2, (uint8_t *)&prn_reply, 1);
    HAL_UART_Transmit(&huart2, (uint8_t *)q_gs_r, 3, 100);

    while (!Printer_CheckDone()) { }

    if (prn_state == PRN_TIMEOUT)
        Log3("[3] GS r 1 : TIMEOUT (%d ms)\r\n", PRN_TIMEOUT_MS);
    else
        Log3("[3] GS r 1 = 0x%02X (%s) after %lu ms\r\n", prn_reply,
             (prn_reply & 0x0C) ? "NO PAPER" : "paper OK",
             (unsigned long)(HAL_GetTick() - prn_t0));

    /* [4] สถานะหลังพิมพ์ */
    HAL_Delay(2000);
    a = Printer_Query(q_esc_v, 3);
    if (a == 0xFFFF) Log3("[4] ESC v : NO REPLY\r\n");
    else             Log3("[4] ESC v = 0x%02X\r\n", a);

    prn_state = PRN_IDLE;
}

/* ================== pipeline แปลงภาพ ================== */
static inline uint32_t PixelGray(uint16_t p)
{
    uint32_t r = ((p >> 11) & 0x1F) << 3;
    uint32_t g = ((p >> 5)  & 0x3F) << 2;
    uint32_t b = (p & 0x1F) << 3;

    return (r * 30 + g * 59 + b * 11) / 100;
}

static void BuildPrintLut(void)
{
    if (print_lut_ready) return;
    float ex = (float)PRINT_GAMMA_X100 / 100.0f;
    for (int i = 0; i < 256; i++)
        print_lut[i] = (uint8_t)(255.0f * powf((float)i / 255.0f, ex) + 0.5f);
    print_lut_ready = 1;
}

void Printer_PrintImage(const uint16_t *px, uint16_t w, uint16_t h)
{
    uint8_t line[PRINT_OUT_W / 8];         /* one output row in bytes */
    uint16_t ow = PRINT_OUT_W;             /* output width in dots */
    uint16_t oh = (uint32_t)h * ow / w;    /* output height in dots (keeps 4:3) */
    uint16_t wb = ow / 8;                  /* output width in bytes */

    /* ตาราง Bayer Matrix 8x8 (ให้ 64 ระดับความเทา ละเอียดและเนียนกว่า 4x4 มาก) */
    static const uint8_t bayer8[8][8] = {
        {  0, 32,  8, 40,  2, 34, 10, 42 },
        { 48, 16, 56, 24, 50, 18, 58, 26 },
        { 12, 44,  4, 36, 14, 46,  6, 38 },
        { 60, 28, 52, 20, 62, 30, 54, 22 },
        {  3, 35, 11, 43,  1, 33,  9, 41 },
        { 51, 19, 59, 27, 49, 17, 57, 25 },
        { 15, 47,  7, 39, 13, 45,  5, 37 },
        { 63, 31, 55, 23, 61, 29, 53, 21 }
    };

    BuildPrintLut();

    const uint8_t init[] = {0x1B, 0x40};
    HAL_UART_Transmit(&huart2, (uint8_t *)init, 2, 100);
    HAL_Delay(100);

    uint8_t hdr[8] = {0x1D, 0x76, 0x30, 0x00,
                      wb & 0xFF, wb >> 8, oh & 0xFF, oh >> 8};
    HAL_UART_Transmit(&huart2, hdr, 8, 100);

    for (uint16_t y = 0; y < oh; y++)
    {
        memset(line, 0, wb);
        for (uint16_t x = 0; x < ow; x++)
        {
            /* Bilinear scaling 160x120 -> 384x288 */
            int32_t sx = ((2 * (int32_t)x + 1) * w * 128 / ow) - 128;
            int32_t sy = ((2 * (int32_t)y + 1) * h * 128 / oh) - 128;

            if (sx < 0) sx = 0;
            if (sy < 0) sy = 0;
            if (sx > ((int32_t)w - 1) * 256) sx = ((int32_t)w - 1) * 256;
            if (sy > ((int32_t)h - 1) * 256) sy = ((int32_t)h - 1) * 256;

            uint32_t x0 = (uint32_t)sx >> 8;
            uint32_t y0 = (uint32_t)sy >> 8;
            uint32_t x1 = (x0 + 1 < w) ? x0 + 1 : x0;
            uint32_t y1 = (y0 + 1 < h) ? y0 + 1 : y0;

            uint32_t fx = (uint32_t)sx & 255;
            uint32_t fy = (uint32_t)sy & 255;

            uint32_t a = PixelGray(px[y0 * w + x0]);
            uint32_t b = PixelGray(px[y0 * w + x1]);
            uint32_t c = PixelGray(px[y1 * w + x0]);
            uint32_t d = PixelGray(px[y1 * w + x1]);

            uint32_t top = a * (256 - fx) + b * fx;
            uint32_t bot = c * (256 - fx) + d * fx;

            uint32_t gray =
                (top * (256 - fy) + bot * fy + 32768) >> 16;
            /* ปรับความสว่าง */
            gray += PRINT_BRIGHTNESS;
            if (gray > 255) gray = 255;

            /* ปรับ Contrast */
            int32_t contrast_val = (int32_t)gray - 128;
            contrast_val = (contrast_val * PRINT_CONTRAST_X100) / 100 + 128;
            gray = (contrast_val < 0) ? 0 : (contrast_val > 255 ? 255 : (uint32_t)contrast_val);

            gray = print_lut[gray];               /* match tones to the camera */

            /* เปลี่ยนมาใช้ Bayer 8x8 และขยายสเกลให้อยู่ในช่วง 2 ถึง 254 พอดี
               ส่งผลให้สีขาวสุด(255)และดำสุด(0)เคลียร์สะอาด ส่วนตรงกลางไล่เฉดเทาละเอียดขึ้น */
            uint32_t threshold = ((uint32_t)bayer8[y & 7][x & 7] * 4) + 2;

            if (gray < threshold)
                line[x >> 3] |= 0x80 >> (x & 7);   /* 1 = black */
        }
        HAL_UART_Transmit(&huart2, line, wb, 500);
        HAL_Delay(PRINT_LINE_DELAY_MS);
    }

    Log3("[print] data sent\r\n");

    /* ---- ถามสถานะกระดาษ แล้วรอไบต์ตอบทาง interrupt (ไม่บล็อก) ---- */
    uint8_t d;
    HAL_UART_AbortReceive_IT(&huart2);
    while (HAL_UART_Receive(&huart2, &d, 1, 2) == HAL_OK) { }   /* ล้างไบต์ค้าง */

    prn_state = PRN_WAIT_REPLY;
    prn_t0 = HAL_GetTick();
    HAL_UART_Receive_IT(&huart2, (uint8_t *)&prn_reply, 1);

    const uint8_t q[] = {0x1D, 0x72, 0x01};                      /* GS r 1 */
    HAL_UART_Transmit(&huart2, (uint8_t *)q, 3, 100);
    /* จบฟังก์ชันตรงนี้ ให้ do_waiting_for_print เป็นตัวรอผล */
}

/* callback แปลง pixel -> dot ดำ/ขาว (ส่งให้ FrameDef.render ใช้)
   ใช้ cur_ph_w / cur_ph_h ที่ Printer_PrintStrip ตั้งไว้ก่อนเรียก */
static uint8_t MyPhotoDot(const uint16_t *px, uint16_t x, uint16_t y)
{
    static const uint8_t bayer8s[8][8] = {
        {  0, 32,  8, 40,  2, 34, 10, 42 },
        { 48, 16, 56, 24, 50, 18, 58, 26 },
        { 12, 44,  4, 36, 14, 46,  6, 38 },
        { 60, 28, 52, 20, 62, 30, 54, 22 },
        {  3, 35, 11, 43,  1, 33,  9, 41 },
        { 51, 19, 59, 27, 49, 17, 57, 25 },
        { 15, 47,  7, 39, 13, 45,  5, 37 },
        { 63, 31, 55, 23, 61, 29, 53, 21 }
    };

    /* map the output dot back to the 160x120 source, 8-bit fraction */
    int32_t sx = ((2 * (int32_t)x + 1) * CAM_WIDTH  * 128 / cur_ph_w) - 128;
    int32_t sy = ((2 * (int32_t)y + 1) * CAM_HEIGHT * 128 / cur_ph_h) - 128;

    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;
    if (sx > ((int32_t)CAM_WIDTH  - 1) * 256) sx = ((int32_t)CAM_WIDTH  - 1) * 256;
    if (sy > ((int32_t)CAM_HEIGHT - 1) * 256) sy = ((int32_t)CAM_HEIGHT - 1) * 256;

    uint32_t x0 = (uint32_t)sx >> 8;
    uint32_t y0 = (uint32_t)sy >> 8;
    uint32_t x1 = (x0 + 1 < CAM_WIDTH)  ? x0 + 1 : x0;
    uint32_t y1 = (y0 + 1 < CAM_HEIGHT) ? y0 + 1 : y0;
    uint32_t fx = (uint32_t)sx & 255;
    uint32_t fy = (uint32_t)sy & 255;

    uint32_t a = PixelGray(px[y0 * CAM_WIDTH + x0]);
    uint32_t b = PixelGray(px[y0 * CAM_WIDTH + x1]);
    uint32_t c = PixelGray(px[y1 * CAM_WIDTH + x0]);
    uint32_t d = PixelGray(px[y1 * CAM_WIDTH + x1]);

    uint32_t top = a * (256 - fx) + b * fx;
    uint32_t bot = c * (256 - fx) + d * fx;
    uint32_t gray = (top * (256 - fy) + bot * fy + 32768) >> 16;   /* bilinear result */

    gray += PRINT_BRIGHTNESS;                                      /* brightness */
    if (gray > 255) gray = 255;

    int32_t cv = ((int32_t)gray - 128) * PRINT_CONTRAST_X100 / 100 + 128;   /* contrast */
    gray = (cv < 0) ? 0 : (cv > 255 ? 255 : (uint32_t)cv);

    gray = print_lut[gray];                                        /* gamma */

    uint32_t thr = ((uint32_t)bayer8s[y & 7][x & 7] * 4) + 2;      /* Bayer 8x8 threshold */
    return (gray < thr) ? 1 : 0;                                   /* 1 = black dot */
}

int Printer_PrintStrip(const FrameDef *fd, const uint16_t *const ph[3])
{
    uint8_t  line[STRIP_WB_MAX];
    uint16_t wb = fd->wb;
    uint16_t oh = fd->h;

    if (wb > STRIP_WB_MAX)
    {
        Log3("[print] strip too wide: %u bytes\r\n", wb);
        return 0;
    }

    cur_ph_w = fd->ph_w;
    cur_ph_h = fd->ph_h;

    BuildPrintLut();

    const uint8_t init[] = {0x1B, 0x40};
    HAL_UART_Transmit(&huart2, (uint8_t *)init, 2, 100);
    HAL_Delay(100);

    uint8_t hdr[8] = {0x1D, 0x76, 0x30, 0x00,
                      wb & 0xFF, wb >> 8, oh & 0xFF, oh >> 8};
    HAL_UART_Transmit(&huart2, hdr, 8, 100);

    for (uint16_t y = 0; y < oh; y++)
    {
        fd->render(y, line, ph, MyPhotoDot);
        HAL_UART_Transmit(&huart2, line, wb, 500);
        Melody_Update();            /* ให้เพลงเดินต่อระหว่างปริ้น (ลูปนี้บล็อกยาว) */
        HAL_Delay(PRINT_LINE_DELAY_MS);
    }

    const uint8_t feed[] = {0x1B, 0x64, 0x04};
    HAL_UART_Transmit(&huart2, (uint8_t *)feed, 3, 100);

    const uint8_t feed_extra[] = {0x1B, 0x4A, 103};
    HAL_UART_Transmit(&huart2, (uint8_t *)feed_extra, 3, 100);

    Log3("[print] data sent\r\n");

    uint8_t d;
    HAL_UART_AbortReceive_IT(&huart2);
    while (HAL_UART_Receive(&huart2, &d, 1, 2) == HAL_OK) { }

    prn_state = PRN_WAIT_REPLY;
    prn_t0 = HAL_GetTick();
    HAL_UART_Receive_IT(&huart2, (uint8_t *)&prn_reply, 1);

    const uint8_t q[] = {0x1D, 0x72, 0x01};                      /* GS r 1 */
    HAL_UART_Transmit(&huart2, (uint8_t *)q, 3, 100);
    return 1;                                                    /* do_waiting_for_print รอผลต่อ */
}
