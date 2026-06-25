/**
 * @file    lcd.c
 * @brief   ILI9341 LCDҺ����������SPI���ߣ�IOģ�ⷽʽ��
 * @note    STM32F429IGT6, ��Ƶ180MHz, ��Ļ2.2�� 320x240
 *
 * ======================== ��Դ���� ========================
 *     LCDģ��               STM32��Ƭ��
 *      VCC          ��       DC5V/3.3V       //��Դ
 *      GND          ��       GND             //��Դ��
 * ==================== Һ���������߽��� =====================
 *  ��ģ��Ĭ��������������ΪSPI����
 *     LCDģ��               STM32��Ƭ��
 *    SDI(MOSI)      ��       PF9             //Һ����SPI����д�ź�
 *    SDO(MISO)      ��       PF8             //Һ����SPI���ݶ��źţ���ѡ��
 * ==================== Һ���������߽��� =====================
 *     LCDģ��               STM32��Ƭ��
 *       LED          ��       PD6             //������ƣ��粻����ƣ���5V/3.3V��
 *       SCK          ��       PF7             //SPIʱ���ź�
 *      DC/RS         ��       PD5             //����/���ݿ����ź�
 *       RST          ��       PD12            //��λ�����ź�
 *       CS           ��       PD11            //Ƭѡ�����ź�
 * ====================== ���������� ========================
 *  �������Ҫ�������ܣ�����Ҫ����
 *     LCDģ��               STM32��Ƭ��
 *      T_IRQ         ��       PH11            //�����ж��ź�
 *      T_DO          ��       PG3             //����SPI���ź�
 *      T_DIN         ��       PI3             //����SPIд�ź�
 *      T_CS          ��       PI8             //����Ƭѡ�ź�
 *      T_CLK         ��       PH6             //����SPIʱ���ź�
 * ==========================================================
 */
#include "lcd.h"
#include "stdlib.h"
#include "delay.h"	 
#include "gpio.h"
#include "bsp_spi.h"

	   
/* LCD�豸�����ṹ�壨Ĭ�������� */
_lcd_dev lcddev;

/* ������ɫ��Ĭ�Ϻ�ɫ����������ɫ��Ĭ�ϰ�ɫ�� */
uint16_t POINT_COLOR = 0x0000, BACK_COLOR = 0xFFFF;  
uint16_t DeviceCode;	 

/**
 * @brief   ��LCDд��8λ����
 * @param   data: ����ֵ
 * @retval  ��
 */
void LCD_WR_REG(uint8_t data)
{ 
   LCD_CS_CLR;     
	 LCD_RS_CLR;	  
   SPI_WriteByte(data);
   LCD_CS_SET;	
}

/**
 * @brief   ��LCDд��8λ����
 * @param   data: ����ֵ
 * @retval  ��
 */
void LCD_WR_DATA(uint8_t data)
{
   LCD_CS_CLR;
	 LCD_RS_SET;
   SPI_WriteByte(data);
   LCD_CS_SET;
}

/**
 * @brief   ��LCD�Ĵ���д������
 * @param   LCD_Reg: �Ĵ�����ַ
 * @param   LCD_RegValue: Ҫд�������
 * @retval  ��
 */
void LCD_WriteReg(uint8_t LCD_Reg, uint16_t LCD_RegValue)
{	
	LCD_WR_REG(LCD_Reg);  
	LCD_WR_DATA(LCD_RegValue);	    		 
}	   

/**
 * @brief   ׼��д��GRAM������дGRAM���
 * @param   ��
 * @retval  ��
 */
void LCD_WriteRAM_Prepare(void)
{
	LCD_WR_REG(lcddev.wramcmd);
}	 

/**
 * @brief   ��LCDд��16λ���ݣ����ֽ��ȷ���
 * @param   Data: 16λ����ֵ
 * @retval  ��
 */
void Lcd_WriteData_16Bit(uint16_t Data)
{	
   LCD_CS_CLR;
   LCD_RS_SET;  
   SPI_WriteByte(Data>>8);
	 SPI_WriteByte(Data);
   LCD_CS_SET;
}

/**
 * @brief   ��ָ��λ�û���һ�����ص�
 * @param   x: ����x����
 * @param   y: ����y����
 * @retval  ��
 */
void LCD_DrawPoint(uint16_t x,uint16_t y)
{
	LCD_SetCursor(x,y);//���ù��λ�� 
	Lcd_WriteData_16Bit(POINT_COLOR); 
}

/**
 * @brief   ȫ�����ָ����ɫ
 * @param   Color: �����ɫ��16λRGB565��
 * @retval  ��
 */
void LCD_Clear(uint16_t Color)
{
  unsigned int i,m;  
	LCD_SetWindows(0,0,lcddev.width-1,lcddev.height-1);   
	LCD_CS_CLR;
	LCD_RS_SET;
	for(i=0;i<lcddev.height;i++)
	{
    for(m=0;m<lcddev.width;m++)
    {	
			Lcd_WriteData_16Bit(Color);
		}
	}
	 LCD_CS_SET;
} 

/**
 * @brief   ��ʼ��LCD��������GPIO��PD5/PD6/PD11/PD12��
 * @param   ��
 * @retval  ��
 */
void LCD_GPIOInit(void)
{
		    GPIO_InitTypeDef GPIO_Initure;
    
    __HAL_RCC_GPIOD_CLK_ENABLE();           //ʹ��GPIOFʱ��
    
    //PD5,PD6,PD11,PD12
    GPIO_Initure.Pin=GPIO_PIN_5| GPIO_PIN_6|GPIO_PIN_11| GPIO_PIN_12;            //PD5,PD6,PD11,PD12
    GPIO_Initure.Mode=GPIO_MODE_OUTPUT_PP;  //�������
    GPIO_Initure.Pull=GPIO_PULLUP;          //����
    GPIO_Initure.Speed=GPIO_SPEED_HIGH;     //����         
    HAL_GPIO_Init(GPIOD,&GPIO_Initure);     //��ʼ��


}

/**
 * @brief   LCDӲ����λ������100ms������50ms��
 * @param   ��
 * @retval  ��
 */
void LCD_RESET(void)
{
	LCD_RST_CLR;
	delay_ms(100);	
	LCD_RST_SET;
	delay_ms(50);
}

/**
 * @brief   LCD��ʼ����SPI���� + ILI9341�Ĵ������� + �������ã�
 * @param   ��
 * @retval  ��
 */
void LCD_Init(void)
{  
	SPI5_Init();	
		  			        /* ��ʼ��SPI */
    SPI_SetSpeed(SPI_BAUDRATEPRESCALER_16); /* ILI9341 SPIʱ��~5.6MHz (90MHz/16) */
	LCD_GPIOInit();                       /* LCD GPIO��ʼ�� */										 
 	LCD_RESET();                          /* LCD Ӳ����λ */
/*=================== ILI9341 ��ʼ���Ĵ������� ===================*/
	LCD_WR_REG(0xCF);                     /* Power control B */
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0xD9);                    /* 0xC1 */
	LCD_WR_DATA(0X30); 
	LCD_WR_REG(0xED);                     /* Power on sequence control */
	LCD_WR_DATA(0x64); 
	LCD_WR_DATA(0x03); 
	LCD_WR_DATA(0X12); 
	LCD_WR_DATA(0X81); 
	LCD_WR_REG(0xE8);                     /* Driver timing control A */
	LCD_WR_DATA(0x85); 
	LCD_WR_DATA(0x10); 
	LCD_WR_DATA(0x7A); 
	LCD_WR_REG(0xCB);                     /* Power control A */
	LCD_WR_DATA(0x39); 
	LCD_WR_DATA(0x2C); 
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0x34); 
	LCD_WR_DATA(0x02); 
	LCD_WR_REG(0xF7);                     /* Pump ratio control */
	LCD_WR_DATA(0x20); 
	LCD_WR_REG(0xEA);                     /* Driver timing control B */
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0x00); 
	LCD_WR_REG(0xC0);                     /* Power control 1, VRH[5:0] */
	LCD_WR_DATA(0x21);                    /* 0x1B */
	LCD_WR_REG(0xC1);                     /* Power control 2, SAP[2:0];BT[3:0] */
	LCD_WR_DATA(0x12);                    /* 0x01 */
	LCD_WR_REG(0xC5);                     /* VCM control 1 */
	LCD_WR_DATA(0x39); 	                  /* 0x3F */
	LCD_WR_DATA(0x37); 	                  /* 0x3C */
	LCD_WR_REG(0xC7);                     /* VCM control 2 */
	LCD_WR_DATA(0XAB);                    /* 0xB0 */
	LCD_WR_REG(0x36);                     /* �洢�����ʿ��� (Memory Access Control) */
	LCD_WR_DATA(0x48); 
	LCD_WR_REG(0x3A);                     /* ���ظ�ʽ���� */
	LCD_WR_DATA(0x55);                    /* 16bit/pixel (RGB565) */
	LCD_WR_REG(0xB1);                     /* ֡���ʿ��� */
	LCD_WR_DATA(0x00);   
	LCD_WR_DATA(0x1B);                    /* 0x1A */
	LCD_WR_REG(0xB6);                     /* ��ʾ���ܿ��� (Display Function Control) */
	LCD_WR_DATA(0x0A); 
	LCD_WR_DATA(0xA2); 
	LCD_WR_REG(0xF2);                     /* 3Gamma���ܽ��� (3Gamma Function Disable) */
	LCD_WR_DATA(0x00); 
	LCD_WR_REG(0x26);                     /* Gamma����ѡ�� (Gamma curve selected) */
	LCD_WR_DATA(0x01);

	LCD_WR_REG(0xE0);                     /* ������GammaУ�� (Positive Gamma) */
	LCD_WR_DATA(0x0F);
	LCD_WR_DATA(0x23);
	LCD_WR_DATA(0x1F);
	LCD_WR_DATA(0x0B);
	LCD_WR_DATA(0x0E);
	LCD_WR_DATA(0x08);
	LCD_WR_DATA(0x4B);
	LCD_WR_DATA(0XA8);
	LCD_WR_DATA(0x3B);
	LCD_WR_DATA(0x0A);
	LCD_WR_DATA(0x14);
	LCD_WR_DATA(0x06);
	LCD_WR_DATA(0x10);
	LCD_WR_DATA(0x09);
	LCD_WR_DATA(0x00);
	LCD_WR_REG(0XE1);                     /* ������GammaУ�� (Negative Gamma) */
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x1C);
	LCD_WR_DATA(0x20);
	LCD_WR_DATA(0x04);
	LCD_WR_DATA(0x10);
	LCD_WR_DATA(0x08);
	LCD_WR_DATA(0x34);
	LCD_WR_DATA(0x47);
	LCD_WR_DATA(0x44);
	LCD_WR_DATA(0x05);
	LCD_WR_DATA(0x0B);
	LCD_WR_DATA(0x09);
	LCD_WR_DATA(0x2F);
	LCD_WR_DATA(0x36);
	LCD_WR_DATA(0x0F);
	LCD_WR_REG(0x2B);                     /* ҳ��ַ���� (Page Address Set) */
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x01);
	LCD_WR_DATA(0x3f);
	LCD_WR_REG(0x2A);                     /* �е�ַ���� (Column Address Set) */
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0xef);	 
	LCD_WR_REG(0x11);                     /* �˳�˯��ģʽ (Exit Sleep) */
	delay_ms(120);
	LCD_WR_REG(0x29);                     /* ������ʾ (Display ON) */		

  LCD_direction(USE_HORIZONTAL);        /* ѡ�������ʾ */
	LCD_LED=1;                            /* �������� */	 
	LCD_Clear(WHITE);                     /* ����Ϊ��ɫ */
}
 
/**
 * @brief   ����LCD��ʾ��������
 * @param   xStar: ������ʼx����
 * @param   yStar: ������ʼy����
 * @param   xEnd:  ���ڽ���x����
 * @param   yEnd:  ���ڽ���y����
 * @retval  ��
 */
void LCD_SetWindows(uint16_t xStar, uint16_t yStar,uint16_t xEnd,uint16_t yEnd)
{	
	LCD_WR_REG(lcddev.setxcmd);	
	LCD_WR_DATA(xStar>>8);
	LCD_WR_DATA(0x00FF&xStar);		
	LCD_WR_DATA(xEnd>>8);
	LCD_WR_DATA(0x00FF&xEnd);

	LCD_WR_REG(lcddev.setycmd);	
	LCD_WR_DATA(yStar>>8);
	LCD_WR_DATA(0x00FF&yStar);		
	LCD_WR_DATA(yEnd>>8);
	LCD_WR_DATA(0x00FF&yEnd);

	LCD_WriteRAM_Prepare();	//��ʼд��GRAM			
}   

/**
 * @brief   ���ù��λ�ã���������Ϊ���㣩
 * @param   Xpos: ����x����
 * @param   Ypos: ����y����
 * @retval  ��
 */
void LCD_SetCursor(uint16_t Xpos, uint16_t Ypos)
{	  	    			
	LCD_SetWindows(Xpos,Ypos,Xpos,Ypos);	
} 

/**
 * @brief   ����LCD��ʾ����
 * @param   direction: 0-0��, 1-90��, 2-180��, 3-270��
 * @retval  ��
 */
void LCD_direction(uint8_t direction)
{ 
			lcddev.setxcmd=0x2A;
			lcddev.setycmd=0x2B;
			lcddev.wramcmd=0x2C;
	switch(direction){		  
		case 0:						 	 		
			lcddev.width=LCD_W;
			lcddev.height=LCD_H;		
			LCD_WriteReg(0x36,(1<<3)|(0<<6)|(0<<7));//BGR==1,MY==0,MX==0,MV==0
		break;
		case 1:
			lcddev.width=LCD_H;
			lcddev.height=LCD_W;
			LCD_WriteReg(0x36,(1<<3)|(0<<7)|(1<<6)|(1<<5));//BGR==1,MY==1,MX==0,MV==1
		break;
		case 2:						 	 		
			lcddev.width=LCD_W;
			lcddev.height=LCD_H;	
			LCD_WriteReg(0x36,(1<<3)|(1<<6)|(1<<7));//BGR==1,MY==0,MX==0,MV==0
		break;
		case 3:
			lcddev.width=LCD_H;
			lcddev.height=LCD_W;
			LCD_WriteReg(0x36,(1<<3)|(1<<7)|(1<<5));//BGR==1,MY==1,MX==0,MV==1
		break;	
		default:break;
	}		
}	 
