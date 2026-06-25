/**
 * @file    lcd.h
 * @brief   ILI9341 LCDҺ��������ͷ�ļ���SPI���ߣ�IOģ�ⷽʽ��
 * @note    STM32F429IGT6, ��Ƶ180MHz, ��Ļ2.2�� 320x240
 */

#ifndef __LCD_H
#define __LCD_H

#include <stdint.h>
#include "stdlib.h"
#include "stm32f4xx_hal.h"

/* λ������, ����PDout��IO��ֱ����� */
#define BITBAND(addr, bitnum)  ((addr & 0xF0000000) + 0x2000000 + ((addr & 0xFFFFF) << 5) + (bitnum << 2))

/* PDout ����� (����GPIOD��ODR�Ĵ���) */
#define PDout(n)   *(volatile uint32_t *)BITBAND((GPIOD_BASE + 0x14), n)

/* LCD�豸�����ṹ�� */
typedef struct
{
    uint16_t width;    /* ��Ļ���� */
    uint16_t height;   /* ��Ļ�߶� */
    uint16_t id;       /* ����IC�ͺ� */
    uint8_t  dir;      /* ��ʾ���� */
    uint16_t wramcmd;  /* дGRAM���� */
    uint16_t setxcmd;  /* ����X�������� */
    uint16_t setycmd;  /* ����Y�������� */
} _lcd_dev;

extern _lcd_dev lcddev;        /* LCD�豸���� */

/* ��ʾ����: 0-���� */
#define USE_HORIZONTAL 0

/* ��Ļ�ֱ��� */
#define LCD_W 240
#define LCD_H 320

extern uint16_t POINT_COLOR;   /* ������ɫ */
extern uint16_t BACK_COLOR;    /* ������ɫ */

/* LCD�������Ŷ��� (GPIOD) */
#define LED   6                 /* PD6 - ������� */
#define CS    11                /* PD11 - Ƭѡ */
#define RS    5                 /* PD5 - ����/����ѡ�� */
#define RST   12                /* PD12 - ��λ */

/* LCD�������ź� */
#define LCD_LED PDout(LED)      /* ���� */
#define LCD_CS  PDout(CS)       /* Ƭѡ */
#define LCD_RS  PDout(RS)       /* ����/���� */
#define LCD_RST PDout(RST)      /* ��λ */

/* �����ø�/�õ� */
#define LCD_CS_SET  LCD_CS=1
#define LCD_RS_SET  LCD_RS=1
#define LCD_RST_SET LCD_RST=1

#define LCD_CS_CLR  LCD_CS=0
#define LCD_RS_CLR  LCD_RS=0
#define LCD_RST_CLR LCD_RST=0

/* ==================== RGB565 ��ɫ���� ==================== */
#define WHITE       0xFFFF      /* ��ɫ */
#define BLACK       0x0000      /* ��ɫ */
#define BLUE        0x001F      /* ��ɫ */
#define BRED        0XF81F      /* ��� */
#define GRED        0XFFE0      /* ���� */
#define GBLUE       0X07FF      /* ���� */
#define RED         0xF800      /* ��ɫ */
#define MAGENTA     0xF81F      /* Ʒ�� */
#define GREEN       0x07E0      /* ��ɫ */
#define CYAN        0x7FFF      /* ��ɫ */
#define YELLOW      0xFFE0      /* ��ɫ */
#define BROWN       0XBC40      /* ��ɫ */
#define BRRED       0XFC07      /* �غ� */
#define GRAY        0X8430      /* ��ɫ */

#define DARKBLUE    0X01CF      /* ���� */
#define LIGHTBLUE   0X7D7C      /* ǳ�� */
#define GRAYBLUE    0X5458      /* ���� */

#define LIGHTGREEN  0X841F      /* ǳ�� */
#define LIGHTGRAY   0XEF5B      /* ǳ�� */
#define LGRAY       0XC618      /* ���� */

#define LGRAYBLUE   0XA651      /* ������ */
#define LBBLUE      0X2B12      /* ǳ���� */

/* ==================== �������� ==================== */

void LCD_Init(void);                                        /* LCD��ʼ�� */
void LCD_DisplayOn(void);                                   /* ������ʾ */
void LCD_DisplayOff(void);                                  /* �ر���ʾ */
void LCD_Clear(uint16_t Color);                             /* ���������ָ����ɫ�� */
void LCD_SetCursor(uint16_t Xpos, uint16_t Ypos);           /* ���ù��λ�� */
void LCD_DrawPoint(uint16_t x, uint16_t y);                 /* �������ص� */
uint16_t LCD_ReadPoint(uint16_t x, uint16_t y);             /* ��ȡ���ص���ɫ */
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);          /* ����ֱ�� */
void LCD_DrawRectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);    /* ���ƾ��� */
void LCD_SetWindows(uint16_t xStar, uint16_t yStar, uint16_t xEnd, uint16_t yEnd); /* ������ʾ���� */

uint16_t LCD_RD_DATA(void);                                 /* ��ȡLCD���� */
void LCD_WriteReg(uint8_t LCD_Reg, uint16_t LCD_RegValue);  /* д�Ĵ��� */
void LCD_WR_DATA(uint8_t data);                             /* д8λ���� */
uint16_t LCD_ReadReg(uint8_t LCD_Reg);                      /* ���Ĵ��� */
void LCD_WriteRAM_Prepare(void);                            /* ׼��дGRAM */
void LCD_WriteRAM(uint16_t RGB_Code);                       /* дGRAM */
uint16_t LCD_ReadRAM(void);                                 /* ��GRAM */
uint16_t LCD_BGR2RGB(uint16_t c);                           /* BGRתRGB */
void LCD_SetParam(void);                                    /* ����LCD���� */
void Lcd_WriteData_16Bit(uint16_t Data);                    /* д16λ���� */
void LCD_direction(uint8_t direction);                      /* ������ʾ���� */
void LCD_GPIOInit(void);                                    /* LCD GPIO��ʼ�� */

#endif
