/* FrameSpotify.h ใช้ naming แบบ FS_* และฟังก์ชัน FameSpotify_RenderRow
   ซึ่งต่างจาก convention ของ frame_wrap.inc (TF_* / TestFrame_RenderRow)
   จึงสร้าง FrameDef สำหรับเฟรมนี้ตรง ๆ แทนการใช้ frame_wrap.inc */

#include <stdint.h>
#include "frame_def.h"
#include "FrameSpotify.h"

static void frame0_render(uint16_t y, uint8_t *line,
                          const uint16_t *const *ph, PhotoDotFn dot)
{
    FameSpotify_RenderRow(y, line, ph, (FS_PhotoDotFn)dot);
}

const FrameDef frame0_def = {
    FS_STRIP_WB, FS_STRIP_H, FS_PH_W, FS_PH_H, frame0_render
};
