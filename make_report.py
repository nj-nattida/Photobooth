# -*- coding: utf-8 -*-
"""
สร้างรายงานอธิบายการทำงานของชิ้นงาน (หัวข้อ 4.1.1 - 4.1.8) เป็นไฟล์ .docx
ชิ้นงาน: ตู้ถ่ายภาพสติกเกอร์อัตโนมัติ (Photo Sticker Booth) บน STM32F767ZI
"""

from docx import Document
from docx.shared import Pt, RGBColor, Inches
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement


TH_FONT = "TH Sarabun New"
EN_FALLBACK = "Angsana New"


def set_cell_bg(cell, color_hex):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement('w:shd')
    shd.set(qn('w:val'), 'clear')
    shd.set(qn('w:color'), 'auto')
    shd.set(qn('w:fill'), color_hex)
    tcPr.append(shd)


def style_base(doc):
    style = doc.styles['Normal']
    style.font.name = TH_FONT
    style.font.size = Pt(15)
    rpr = style.element.get_or_add_rPr()
    rfonts = rpr.get_or_add_rFonts()
    rfonts.set(qn('w:ascii'), TH_FONT)
    rfonts.set(qn('w:hAnsi'), TH_FONT)
    rfonts.set(qn('w:cs'), TH_FONT)


def set_run_font(run, size=15, bold=False, color=None):
    run.font.name = TH_FONT
    run.font.size = Pt(size)
    run.font.bold = bold
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.get_or_add_rFonts()
    rfonts.set(qn('w:ascii'), TH_FONT)
    rfonts.set(qn('w:hAnsi'), TH_FONT)
    rfonts.set(qn('w:cs'), TH_FONT)
    if color:
        run.font.color.rgb = color


def add_heading(doc, text, size=18, color=RGBColor(0x1F, 0x3B, 0x73)):
    p = doc.add_paragraph()
    p.space_before = Pt(10)
    run = p.add_run(text)
    set_run_font(run, size=size, bold=True, color=color)
    return p


def add_sub(doc, text, size=16, color=RGBColor(0x2E, 0x5B, 0x9A)):
    p = doc.add_paragraph()
    run = p.add_run(text)
    set_run_font(run, size=size, bold=True, color=color)
    return p


def add_para(doc, text, size=15, bold=False, align=None, indent=None):
    p = doc.add_paragraph()
    if align:
        p.alignment = align
    if indent is not None:
        p.paragraph_format.left_indent = Inches(indent)
    run = p.add_run(text)
    set_run_font(run, size=size, bold=bold)
    return p


def add_bullet(doc, text, size=15, level=0):
    p = doc.add_paragraph(style='List Bullet')
    p.paragraph_format.left_indent = Inches(0.3 + 0.3 * level)
    run = p.add_run(text)
    set_run_font(run, size=size)
    return p


RED = RGBColor(0xC0, 0x00, 0x00)


def add_fill(doc, text, size=15, indent=None):
    """ย่อหน้าที่เป็นข้อความสีแดงให้ผู้จัดทำเติมเอง"""
    p = doc.add_paragraph()
    if indent is not None:
        p.paragraph_format.left_indent = Inches(indent)
    run = p.add_run(text)
    set_run_font(run, size=size, bold=True, color=RED)
    return p


def add_red_run(paragraph, text, size=15, bold=True):
    """เติม run สีแดงต่อท้าย paragraph ที่มีอยู่"""
    run = paragraph.add_run(text)
    set_run_font(run, size=size, bold=bold, color=RED)
    return run


def add_image_placeholder(doc, caption, height_in=2.2):
    """กล่องกรอบสำหรับวางรูป + คำบรรยายสีแดง (ผู้จัดทำนำรูปมาวางแทน)"""
    tbl = doc.add_table(rows=1, cols=1)
    tbl.style = 'Table Grid'
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = tbl.rows[0].cells[0]
    cell.width = Inches(5.5)
    # ทำให้กล่องสูงพอวางรูป
    p1 = cell.paragraphs[0]
    p1.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r1 = p1.add_run("[ พื้นที่สำหรับแนบรูป ]")
    set_run_font(r1, size=15, bold=True, color=RED)
    for _ in range(int(height_in * 2)):
        pp = cell.add_paragraph()
        pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cap = doc.add_paragraph()
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    rc = cap.add_run(caption)
    set_run_font(rc, size=13, bold=True, color=RED)
    return tbl


def add_table(doc, headers, rows, widths=None, header_bg="1F3B73"):
    table = doc.add_table(rows=1, cols=len(headers))
    table.style = 'Table Grid'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    hdr = table.rows[0].cells
    for i, h in enumerate(headers):
        set_cell_bg(hdr[i], header_bg)
        p = hdr[i].paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        run = p.add_run(h)
        set_run_font(run, size=14, bold=True, color=RGBColor(0xFF, 0xFF, 0xFF))
    for r in rows:
        cells = table.add_row().cells
        for i, val in enumerate(r):
            p = cells[i].paragraphs[0]
            run = p.add_run(str(val))
            set_run_font(run, size=14)
    if widths:
        for i, w in enumerate(widths):
            for row in table.rows:
                row.cells[i].width = Inches(w)
    return table


# ============================================================
doc = Document()
style_base(doc)

sec = doc.sections[0]
sec.left_margin = Inches(1.0)
sec.right_margin = Inches(1.0)
sec.top_margin = Inches(0.9)
sec.bottom_margin = Inches(0.9)

# ----- หน้าปก / ชื่อรายงาน -----
title = doc.add_paragraph()
title.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = title.add_run("รายงานอธิบายการทำงานของชิ้นงาน")
set_run_font(r, size=26, bold=True, color=RGBColor(0x1F, 0x3B, 0x73))

sub = doc.add_paragraph()
sub.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = sub.add_run("ตู้ถ่ายภาพสติกเกอร์อัตโนมัติ (Photo Sticker Booth)")
set_run_font(r, size=19, bold=True)

sub2 = doc.add_paragraph()
sub2.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = sub2.add_run("บนไมโครคอนโทรลเลอร์ STM32F767ZI")
set_run_font(r, size=17)

doc.add_paragraph()

# ----- ส่วนผู้จัดทำ (เติมเอง) -----
cover = doc.add_paragraph()
cover.alignment = WD_ALIGN_PARAGRAPH.CENTER
add_red_run(cover, "รายวิชา: _______________________", size=15)
cover2 = doc.add_paragraph()
cover2.alignment = WD_ALIGN_PARAGRAPH.CENTER
add_red_run(cover2, "จัดทำโดย: ____________________  รหัสนักศึกษา: ____________", size=15)
cover3 = doc.add_paragraph()
cover3.alignment = WD_ALIGN_PARAGRAPH.CENTER
add_red_run(cover3, "____________________  รหัสนักศึกษา: ____________", size=15)
cover4 = doc.add_paragraph()
cover4.alignment = WD_ALIGN_PARAGRAPH.CENTER
add_red_run(cover4, "อาจารย์ผู้สอน: ____________________", size=15)

note = doc.add_paragraph()
note.alignment = WD_ALIGN_PARAGRAPH.CENTER
rn = note.add_run("(ข้อความ/ช่องว่างที่เป็นสีแดงในรายงานนี้ คือจุดที่ให้ผู้จัดทำกรอกหรือแนบรูปเพิ่มเอง)")
set_run_font(rn, size=12, color=RED)

doc.add_page_break()

# ============================================================
# 4.1.1 ที่มา / แรงบันดาลใจ
add_heading(doc, "4.1.1 ที่มาของชิ้นงาน / แรงบันดาลใจ")
add_para(doc,
    "ปัจจุบันตู้ถ่ายภาพสติกเกอร์ (Photo Sticker Booth / เครื่องถ่ายรูปสติกเกอร์) "
    "ได้รับความนิยมอย่างมากในหมู่วัยรุ่น เนื่องจากให้ประสบการณ์การถ่ายภาพที่สนุก "
    "สามารถเลือกเฟรมตกแต่งและพิมพ์ออกมาเป็นสติกเกอร์เก็บเป็นที่ระลึกได้ทันที "
    "คณะผู้จัดทำจึงเกิดแรงบันดาลใจที่จะนำความรู้ด้านไมโครคอนโทรลเลอร์มาสร้างตู้ถ่ายภาพ"
    "สติกเกอร์ขนาดย่อมด้วยตนเอง โดยใช้บอร์ด STM32F767ZI เป็นหน่วยประมวลผลหลัก")
add_para(doc,
    "ชิ้นงานนี้รวมการทำงานของอุปกรณ์ต่อพ่วงหลายชนิดเข้าด้วยกัน ได้แก่ กล้องดิจิทัล "
    "จอแสดงผล LCD ปุ่มกด ลำโพง (บัซเซอร์) และเครื่องพิมพ์ความร้อน ทำให้ผู้ใช้สามารถ "
    "ถ่ายภาพ เลือกเฟรม เลือกภาพ และสั่งพิมพ์สติกเกอร์ออกมาได้ครบวงจรในเครื่องเดียว "
    "ถือเป็นการบูรณาการความรู้เรื่อง Interrupt, PWM, การสื่อสาร (I2C/SPI/UART/DCMI) "
    "และการประมวลผลภาพเข้าด้วยกันอย่างเป็นรูปธรรม")

# ============================================================
# 4.1.2 การออกแบบ
add_heading(doc, "4.1.2 การออกแบบ")
add_para(doc,
    "ระบบออกแบบให้ทำงานแบบ State Machine โดยมีบอร์ด STM32F767ZI เป็นศูนย์กลาง "
    "ควบคุมอุปกรณ์ต่อพ่วงผ่านบัสสื่อสารที่เหมาะกับแต่ละอุปกรณ์ ดังนี้")
add_bullet(doc, "กล้อง OV5640 : รับภาพผ่าน DCMI (Parallel) + DMA และตั้งค่าผ่าน I2C1")
add_bullet(doc, "จอ LCD ILI9341 : แสดงผลผ่าน SPI5")
add_bullet(doc, "เครื่องพิมพ์ความร้อน (Thermal Printer) : สื่อสารผ่าน USART2 ด้วยคำสั่ง ESC/POS")
add_bullet(doc, "บัซเซอร์ : สร้างเสียงด้วยสัญญาณ PWM จาก TIM2")
add_bullet(doc, "ปุ่มกด 4 ปุ่ม (แดง/เหลือง/น้ำเงิน/เขียว) : อ่านผ่าน GPIO (พอร์ต F) และ Interrupt (EXTI)")
add_bullet(doc, "พอร์ต Debug : ส่ง log ผ่าน USART3 ไปยังคอมพิวเตอร์")

# 4.1.2.1 แผนภาพการเชื่อมต่อ
add_sub(doc, "4.1.2.1 แผนภาพการเชื่อมต่ออุปกรณ์ภายนอกกับไมโครคอนโทรลเลอร์")
add_para(doc,
    "ตารางด้านล่างแสดงการเชื่อมต่ออุปกรณ์ภายนอกกับบอร์ด STM32F767ZI "
    "พร้อมบัสสื่อสารและขาสัญญาณที่ใช้งานจริงในโปรแกรม")
add_table(doc,
    ["อุปกรณ์ภายนอก", "วิธีเชื่อมต่อ / บัส", "ขา (Pin) ที่ใช้"],
    [
        ["กล้อง OV5640", "DCMI (8-bit) + DMA2", "D0-D7, PIXCLK, HSYNC, VSYNC"],
        ["", "I2C1 (ตั้งค่า register)", "SCL/SDA"],
        ["", "XCLK (PWM clock) จาก TIM1_CH1", "PE9"],
        ["", "PWDN / RESET", "CAM_PWDN, CAM_RST (พอร์ต D)"],
        ["จอ LCD ILI9341", "SPI5 + ขาควบคุม", "CS, RST, DC (พอร์ต C)"],
        ["เครื่องพิมพ์ความร้อน", "USART2 (ESC/POS)", "TX/RX"],
        ["บัซเซอร์", "PWM จาก TIM2_CH1", "PA5"],
        ["ปุ่มกด เขียว (Green)", "GPIO Input / EXTI0", "PF0"],
        ["ปุ่มกด น้ำเงิน (Blue/NEXT)", "GPIO Input", "PF1"],
        ["ปุ่มกด เหลือง (Yellow/SELECT)", "GPIO Input", "PF2"],
        ["ปุ่มกด แดง (Red/PREVIOUS)", "GPIO Input", "PF10"],
        ["พอร์ต Debug (UART)", "USART3", "TX/RX"],
    ],
    widths=[2.3, 2.5, 2.2])

add_para(doc, "")
add_para(doc, "ภาพรวมการเชื่อมต่อ (Block Diagram):", bold=True)

# Block diagram แบบตาราง 3 คอลัมน์: input - MCU - output
bd = doc.add_table(rows=1, cols=3)
bd.style = 'Table Grid'
bd.alignment = WD_TABLE_ALIGNMENT.CENTER
c = bd.rows[0].cells
left_txt = ("[ INPUT ]\n"
            "กล้อง OV5640\n(DCMI+DMA / I2C1)\n\n"
            "ปุ่มกด 4 ปุ่ม\n(GPIO-F / EXTI)")
mid_txt = ("====>\n\n"
           "STM32F767ZI\n(State Machine)\n\n"
           "====>")
right_txt = ("[ OUTPUT ]\n"
             "จอ LCD ILI9341\n(SPI5)\n\n"
             "เครื่องพิมพ์ความร้อน\n(USART2 / ESC-POS)\n\n"
             "บัซเซอร์\n(PWM-TIM2)")
for cell, txt, bg in zip(c, [left_txt, mid_txt, right_txt],
                         ["E8EEF7", "1F3B73", "E8EEF7"]):
    set_cell_bg(cell, bg)
    p = cell.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run(txt)
    is_mid = (txt == mid_txt)
    set_run_font(run, size=13, bold=is_mid,
                 color=RGBColor(0xFF, 0xFF, 0xFF) if is_mid else None)

add_para(doc, "")
add_image_placeholder(doc, "รูปที่ 1 แผนภาพการเชื่อมต่อวงจรจริง / schematic (แนบรูปเพิ่ม)")
add_para(doc, "")

# 4.1.2.2 Flow chart
add_sub(doc, "4.1.2.2 Flow Chart")
add_para(doc,
    "ระบบทำงานเป็นลำดับขั้น (State Machine) ตามผังงานด้านล่าง เริ่มจากหน้า idle "
    "เมื่อผู้ใช้กดปุ่มเริ่ม เครื่องจะถ่ายภาพ เลือกเฟรม เลือกภาพ แล้วสั่งพิมพ์ "
    "ก่อนกลับสู่หน้า idle อีกครั้ง")

flow_steps = [
    "เริ่มต้น (Power On) / ตั้งค่า Peripherals, กล้อง, จอ, PWM, Timer Interrupt",
    "idle : แสดงหน้า Welcome รอผู้ใช้กดปุ่มเริ่ม",
    "image : ถ่ายภาพต่อเนื่อง 6 รูป (นับถอยหลัง 5 วินาที + เสียงชัตเตอร์)",
    "frame_selected : ให้ผู้ใช้เลือกเฟรม 1 ใน 6 แบบด้วยปุ่ม PREVIOUS/NEXT/SELECT",
    "image_selected : ให้ผู้ใช้เลือกภาพที่จะพิมพ์ตามจำนวนช่องของเฟรม",
    "print : เล่นเพลง + ประมวลผลภาพ (dithering) แล้วส่งพิมพ์ผ่าน UART",
    "waiting_for_print : รอสถานะตอบกลับจากเครื่องพิมพ์ (ตรวจกระดาษ)",
    "แสดงผล Done! / Out of paper แล้ววนกลับสู่ idle",
]
ft = doc.add_table(rows=0, cols=1)
ft.style = 'Table Grid'
ft.alignment = WD_TABLE_ALIGNMENT.CENTER
for i, step in enumerate(flow_steps):
    cell = ft.add_row().cells[0]
    bg = "1F3B73" if (i == 0 or i == len(flow_steps) - 1) else "E8EEF7"
    set_cell_bg(cell, bg)
    p = cell.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run(step)
    first_last = (i == 0 or i == len(flow_steps) - 1)
    set_run_font(run, size=13, bold=first_last,
                 color=RGBColor(0xFF, 0xFF, 0xFF) if first_last else None)
    if i < len(flow_steps) - 1:
        arr = doc.add_paragraph()
        arr.alignment = WD_ALIGN_PARAGRAPH.CENTER
        rr = arr.add_run("↓")
        set_run_font(rr, size=14, bold=True)

add_para(doc, "")

# ============================================================
# 4.1.3 ฟังก์ชันสำคัญ
add_heading(doc, "4.1.3 อธิบายฟังก์ชันสำคัญ")
add_table(doc,
    ["ฟังก์ชัน / ไฟล์", "หน้าที่"],
    [
        ["Camera_Init() [camera.c]",
         "ลงทะเบียน I2C callback, อ่าน Chip ID (0x5640) และตั้งค่ากล้องเป็นโหมด 160x120 RGB565"],
        ["take_pics() [states.c]",
         "ควบคุมการถ่ายภาพแบบนับถอยหลัง 5 วินาที สั่ง DMA รับเฟรมจากกล้อง และเก็บลง FrameBuffer"],
        ["HAL_DCMI_FrameEventCallback() [states.c]",
         "Interrupt ของ DCMI ตั้ง flag frame_ready=1 เมื่อรับภาพ 1 เฟรมเสร็จ"],
        ["HAL_TIM_PeriodElapsedCallback() [states.c]",
         "Interrupt ของ Timer (TIM3) ใช้ trigger การถ่ายภาพเป็นระยะเมื่อไม่ได้อยู่สถานะ image"],
        ["do_frame_selected_update() [states.c]",
         "อ่านปุ่มเลือกเฟรม (PREVIOUS/NEXT/SELECT) พร้อม debounce และวาดหมายเลขเฟรม"],
        ["do_image_selected_update() [states.c]",
         "เลือก/ยกเลิกภาพที่จะพิมพ์ ตามจำนวนช่องของเฟรม และยืนยันด้วยปุ่มเขียว"],
        ["Printer_PrintStrip() [printer.c]",
         "ส่งคำสั่ง ESC/POS ไปยังเครื่องพิมพ์ทีละแถว โดยเรียก render ของเฟรมเพื่อวางภาพลงช่อง"],
        ["MyPhotoDot() [printer.c]",
         "แปลงพิกเซล RGB565 เป็นจุดขาว-ดำ ด้วย bilinear scaling + Bayer 8x8 dithering"],
        ["HAL_UART_RxCpltCallback() [printer.c]",
         "Interrupt ของ USART2 รับไบต์สถานะตอบกลับจากเครื่องพิมพ์ (ตรวจกระดาษหมด)"],
        ["Buzzer_Tone()/Melody_Update() [buzzer.c]",
         "สร้างเสียงด้วย PWM (TIM2) ปรับความถี่โน้ต เล่นเสียงชัตเตอร์และเพลงประกอบ"],
        ["state_list[].do_state() [states.c/main.c]",
         "ตาราง State Machine ที่ main loop เรียกวนเพื่อขับการทำงานของทั้งระบบ"],
    ],
    widths=[2.8, 4.2])

# ============================================================
# 4.1.4 รายการอุปกรณ์ ราคา link
add_heading(doc, "4.1.4 รายการอุปกรณ์ ราคา และ Link")
add_para(doc,
    "หมายเหตุ: ราคาเป็นราคาโดยประมาณ ณ ช่วงจัดทำรายงาน อาจเปลี่ยนแปลงตามร้านค้าและช่วงเวลา "
    "โปรดตรวจสอบราคาปัจจุบันจากลิงก์อีกครั้ง")
add_para(doc,
    "ช่องราคาและลิงก์เป็นค่าโดยประมาณ (สีแดง) ให้ผู้จัดทำแก้เป็นราคาจริงและลิงก์สินค้าที่ซื้อมา")
_items = [
    ["1", "บอร์ด STM32F767ZI (NUCLEO-F767ZI)", "1,200 - 1,800", "ใส่ลิงก์สินค้า"],
    ["2", "โมดูลกล้อง OV5640 (DCMI)", "250 - 450", "ใส่ลิงก์สินค้า"],
    ["3", "จอ LCD TFT ILI9341 2.4-2.8 นิ้ว (SPI)", "120 - 250", "ใส่ลิงก์สินค้า"],
    ["4", "เครื่องพิมพ์ความร้อน (Thermal Printer 58mm)", "450 - 900", "ใส่ลิงก์สินค้า"],
    ["5", "กระดาษความร้อน (Thermal Paper) ม้วน", "20 - 40", "ใส่ลิงก์สินค้า"],
    ["6", "บัซเซอร์ (Passive Buzzer)", "10 - 30", "ใส่ลิงก์สินค้า"],
    ["7", "ปุ่มกด (Push Button) x4", "5 - 10 /ตัว", "ใส่ลิงก์สินค้า"],
    ["8", "สายไฟ / Jumper / Breadboard", "80 - 150", "ใส่ลิงก์สินค้า"],
    ["", "รวมโดยประมาณ", "ประมาณ 2,200 - 4,000", ""],
]
_headers = ["ลำดับ", "อุปกรณ์", "ราคาโดยประมาณ (บาท)", "แหล่งอ้างอิง / Link"]
_t = doc.add_table(rows=1, cols=4)
_t.style = 'Table Grid'
_t.alignment = WD_TABLE_ALIGNMENT.CENTER
_hc = _t.rows[0].cells
for i, h in enumerate(_headers):
    set_cell_bg(_hc[i], "1F3B73")
    _p = _hc[i].paragraphs[0]
    _p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    _r = _p.add_run(h)
    set_run_font(_r, size=14, bold=True, color=RGBColor(0xFF, 0xFF, 0xFF))
for row in _items:
    _cells = _t.add_row().cells
    for i, val in enumerate(row):
        _p = _cells[i].paragraphs[0]
        _r = _p.add_run(str(val))
        # คอลัมน์ราคา (2) และลิงก์ (3) ให้เป็นสีแดงเพื่อเติม/ตรวจสอบเอง
        if i in (2, 3) and val:
            set_run_font(_r, size=14, bold=True, color=RED)
        else:
            set_run_font(_r, size=14)
for i, w in enumerate([0.6, 2.9, 1.8, 1.9]):
    for row in _t.rows:
        row.cells[i].width = Inches(w)

# ============================================================
# 4.1.5 ผลการทำงาน
add_heading(doc, "4.1.5 ผลการทำงาน")
add_para(doc, "ชิ้นงานสามารถทำงานได้ครบวงจรตามที่ออกแบบไว้ โดยมีผลการทำงานดังนี้")
add_bullet(doc, "เมื่อเปิดเครื่อง จอแสดงหน้า Welcome และรอผู้ใช้กดปุ่มเริ่ม")
add_bullet(doc, "ถ่ายภาพต่อเนื่องได้ 6 รูป พร้อมนับถอยหลังบนจอและมีเสียงชัตเตอร์ทุกครั้งที่ถ่าย")
add_bullet(doc, "เลือกเฟรมตกแต่งได้ 6 แบบ (เช่น Movie, News, Spotify, Flight, Receipt, Wanted) ผ่านปุ่มกด")
add_bullet(doc, "เลือกภาพที่ต้องการพิมพ์ได้ตามจำนวนช่องของเฟรมที่เลือก")
add_bullet(doc, "พิมพ์สติกเกอร์ออกทางเครื่องพิมพ์ความร้อน พร้อมเล่นเพลงประกอบระหว่างพิมพ์")
add_bullet(doc, "ตรวจสอบสถานะเครื่องพิมพ์ได้ เช่น กระดาษหมด (Out of paper) หรือพิมพ์สำเร็จ (Done!)")
add_para(doc,
    "คุณภาพของภาพที่พิมพ์ได้รับการปรับปรุงด้วยเทคนิค bilinear scaling และ Bayer 8x8 dithering "
    "พร้อมการปรับ brightness/contrast/gamma เพื่อให้โทนภาพบนกระดาษความร้อนใกล้เคียงภาพจริง")
add_para(doc, "")
add_image_placeholder(doc, "รูปที่ 2 ชิ้นงานจริง / ขณะใช้งาน (แนบรูปถ่ายชิ้นงาน)")
add_para(doc, "")
add_image_placeholder(doc, "รูปที่ 3 ตัวอย่างสติกเกอร์ที่พิมพ์ออกมา (แนบรูปผลลัพธ์)")
add_para(doc, "")

# ============================================================
# 4.1.6 ปัญหาและแนวทางแก้ไข
add_heading(doc, "4.1.6 ปัญหาอุปสรรคที่พบและแนวทางการแก้ไข")
add_table(doc,
    ["ปัญหาที่พบ", "แนวทางการแก้ไข"],
    [
        ["กล้อง OV5640 สื่อสาร I2C ไม่เสถียร อ่าน register ล้มเหลว",
         "เพิ่มฟังก์ชัน CAM_I2C_Recover() ที่ deinit/init I2C ใหม่ และ retry การอ่านสูงสุด 5 ครั้ง"],
        ["ภาพที่พิมพ์ออกมามืด/สว่างเกินไป และเฉดเทาเป็นริ้ว",
         "เปลี่ยนจาก dithering 4x4 เป็น Bayer 8x8 และเพิ่มพารามิเตอร์ brightness/contrast/gamma ใน app_config.h"],
        ["การรอผลตอบกลับจากเครื่องพิมพ์ทำให้โปรแกรมค้าง (blocking)",
         "ใช้ UART Interrupt (HAL_UART_Receive_IT) ร่วมกับ state machine และ timeout เพื่อไม่ให้บล็อก main loop"],
        ["ปุ่มกดมีการเด้ง (bounce) ทำให้ทำงานซ้ำ",
         "เพิ่ม software debounce โดยใช้ตัวนับเวลา SysTick และหน่วงเวลาตามปุ่มแต่ละสี"],
        ["เสียงชัตเตอร์กับเสียงเพลงแย่งช่อง PWM เดียวกัน",
         "ออกแบบให้ Shutter_Beep() ข้ามการทำงานเมื่อมีเพลงกำลังเล่น และใช้การปิดเสียงแบบ non-blocking"],
        ["เสียงค้างหลังถ่ายภาพครบ",
         "เรียก Buzzer_Tone(0) และ Shutter_Cancel() เพื่อปิดเสียงเมื่อจบ session"],
    ],
    widths=[3.3, 3.7])

# ============================================================
# 4.1.7 การประยุกต์ความรู้จากวิชาอื่น
add_heading(doc, "4.1.7 การประยุกต์ความรู้จากวิชาอื่น")
add_bullet(doc, "ไมโครคอนโทรลเลอร์ / ระบบฝังตัว : การใช้ Interrupt, Timer, PWM, DMA และบัสสื่อสาร I2C/SPI/UART/DCMI")
add_bullet(doc, "การเขียนโปรแกรมภาษา C : การออกแบบโครงสร้าง State Machine, pointer to function, และการแยกโมดูล")
add_bullet(doc, "การประมวลผลภาพดิจิทัล : การแปลงสี RGB565 เป็น grayscale, bilinear interpolation และ dithering")
add_bullet(doc, "สัญญาณและระบบ : ความสัมพันธ์ระหว่างความถี่ PWM กับโน้ตดนตรี (สร้างเสียงเพลง)")
add_bullet(doc, "อิเล็กทรอนิกส์ : การต่อวงจรปุ่มกด บัซเซอร์ และการจัดการสัญญาณ GPIO")
add_bullet(doc, "การสื่อสารข้อมูล : โปรโตคอล ESC/POS ของเครื่องพิมพ์ความร้อน และการ handshake รับสถานะกลับ")

# ============================================================
# 4.1.8 เอกสารอ้างอิง
add_heading(doc, "4.1.8 เอกสารอ้างอิง")
refs = [
    "STMicroelectronics. STM32F767xx Datasheet / Reference Manual (RM0410). https://www.st.com",
    "STMicroelectronics. UM1974 - STM32 Nucleo-144 boards (NUCLEO-F767ZI). https://www.st.com",
    "OmniVision. OV5640 Camera Sensor Datasheet.",
    "ILITEK. ILI9341 TFT LCD Single Chip Driver Datasheet.",
    "Epson/Generic. ESC/POS Command Reference (Thermal Printer).",
    "STMicroelectronics. STM32Cube HAL Driver Documentation. https://www.st.com",
]
for i, ref in enumerate(refs, 1):
    add_para(doc, f"[{i}] {ref}", size=14, indent=0.3)

# ============================================================
out = r"d:\2569\term1\mad\mad-project\รายงานชิ้นงาน_PhotoStickerBooth.docx"
doc.save(out)
print("SAVED:", out)
