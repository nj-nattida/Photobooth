#ifndef FRAME_DEF_H
#define FRAME_DEF_H

#include <stdint.h>

/* callback แปลง pixel -> dot ดำ/ขาว (ตรงกับ MyPhotoDot ใน main.c) */
typedef uint8_t (*PhotoDotFn)(const uint16_t *px, uint16_t x, uint16_t y);

typedef struct {
    uint16_t wb;          /* ความกว้าง strip (ไบต์) = TF_STRIP_WB */
    uint16_t h;           /* ความสูง strip (dot)    = TF_STRIP_H  */
    uint16_t ph_w, ph_h;  /* ขนาดช่องรูป            = TF_PH_W / TF_PH_H */
    void   (*render)(uint16_t y, uint8_t *line,
                     const uint16_t *const *ph, PhotoDotFn dot);
} FrameDef;

#endif
