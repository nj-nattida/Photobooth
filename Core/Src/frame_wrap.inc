/* ไฟล์ร่วมของ frame0.c .. frame5.c
   ก่อน include ไฟล์นี้ ต้อง define:
     FRAME_HEADER  ชื่อ header เช่น "FrameMovie.h"
     FRAME_SYM     ชื่อ FrameDef ที่ export เช่น frame1_def
     FRAME_RENDER  ชื่อฟังก์ชัน render ที่ไม่ซ้ำ เช่น frame1_render

   header ที่ใช้ร่วมกับไฟล์นี้ต้องใช้ naming แบบ:
     ฟังก์ชัน render : TestFrame_RenderRow
     ขนาด strip      : TF_STRIP_WB / TF_STRIP_H / TF_PH_W / TF_PH_H
   ถ้า header ใช้ prefix อื่น (เช่น FrameSpotify.h ใช้ FS_*) ให้ frame*.c
   ทำ alias #define ชื่อเหล่านี้ให้ตรงก่อน include ไฟล์นี้ */

#include <stdint.h>
#include "frame_def.h"

/* เปลี่ยนชื่อฟังก์ชันในตัว header ให้ไม่ซ้ำกันระหว่างไฟล์ (กรณี header ประกาศแบบไม่ static) */
#define TestFrame_RenderRow FRAME_RENDER
#include FRAME_HEADER

static void frame_render_thunk(uint16_t y, uint8_t *line,
                               const uint16_t *const *ph, PhotoDotFn dot)
{
    FRAME_RENDER(y, line, ph, dot);
}

const FrameDef FRAME_SYM = {
    TF_STRIP_WB, TF_STRIP_H, TF_PH_W, TF_PH_H, frame_render_thunk
};
