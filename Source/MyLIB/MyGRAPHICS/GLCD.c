/****************************************Copyright (c)**************************************************                         
**
**                                 http://www.powermcu.com
**
**--------------File Info-------------------------------------------------------------------------------
** File name:			GLCD.c
** Descriptions:		Has been tested SSD1289¡¢ILI9320¡¢R61505U¡¢SSD1298¡¢ST7781¡¢SPFD5408B¡¢ILI9325¡¢ILI9328¡¢
**						HX8346A¡¢HX8347A
**------------------------------------------------------------------------------------------------------
** Created by:			AVRman
** Created date:		2012-3-10
** Version:					1.3
** Descriptions:		The original version
**
**------------------------------------------------------------------------------------------------------
** Modified by:			Paolo Bernardi
** Modified date:		03/01/2020
** Version:					2.0
** Descriptions:		simple arrangement for screen usage
********************************************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "MyGRAPHICS.h"
#include "GLCD.h" 
#include "AsciiLib.h"

/* Private variables ---------------------------------------------------------*/
static uint8_t LCD_Code;

/* Private define ------------------------------------------------------------*/
#define  ILI9320    0  /* 0x9320 */
#define  ILI9325    1  /* 0x9325 */
#define  ILI9328    2  /* 0x9328 */
#define  ILI9331    3  /* 0x9331 */
#define  SSD1298    4  /* 0x8999 */
#define  SSD1289    5  /* 0x8989 */
#define  ST7781     6  /* 0x7783 */
#define  LGDP4531   7  /* 0x4531 */
#define  SPFD5408B  8  /* 0x5408 */
#define  R61505U    9  /* 0x1505 0x0505 */
#define  HX8346A		10 /* 0x0046 */  
#define  HX8347D    11 /* 0x0047 */
#define  HX8347A    12 /* 0x0047 */	
#define  LGDP4535   13 /* 0x4535 */  
#define  SSD2119    14 /* 3.5 LCD 0x9919 */

/*******************************************************************************
* Function Name  : Lcd_Configuration
* Description    : Configures LCD Control lines
* Input          : None
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static void LCD_Configuration(void)
{
	/* Configure the LCD Control pins */
	
	/* EN = P0.19 , LE = P0.20 , DIR = P0.21 , CS = P0.22 , RS = P0.23 , RS = P0.23 */
	/* RS = P0.23 , WR = P0.24 , RD = P0.25 , DB[0.7] = P2.0...P2.7 , DB[8.15]= P2.0...P2.7 */  
	LPC_GPIO0->FIODIR   |= 0x03f80000;
	LPC_GPIO0->FIOSET    = 0x03f80000;
}

/*******************************************************************************
* Function Name  : LCD_Send
* Description    : LCDÐ´Êý¾Ý
* Input          : - byte: byte to be sent
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) void LCD_Send (uint16_t byte) 
{
	LPC_GPIO2->FIODIR |= 0xFF;          /* P2.0...P2.7 Output */
	LCD_DIR(1)		   				    				/* Interface A->B */
	LCD_EN(0)	                        	/* Enable 2A->2B */
	LPC_GPIO2->FIOPIN =  byte;          /* Write D0..D7 */
	LCD_LE(1)                         
	LCD_LE(0)														/* latch D0..D7	*/
	LPC_GPIO2->FIOPIN =  byte >> 8;     /* Write D8..D15 */
}

/*******************************************************************************
* Function Name  : wait_delay
* Description    : Delay Time
* Input          : - nCount: Delay Time
* Output         : None
* Return         : None
* Return         : None
* Attention		 : None 
*******************************************************************************/
static void wait_delay(volatile int count)
{
	while(count--);
}

/*******************************************************************************
* Function Name  : LCD_Read
* Description    : LCD¶ÁÊý¾Ý
* Input          : - byte: byte to be read
* Output         : None
* Return         : ·µ»Ø¶ÁÈ¡µ½µÄÊý¾Ý
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) uint16_t LCD_Read (void) 
{
	uint16_t value;
	
	LPC_GPIO2->FIODIR &= ~(0xFF);              /* P2.0...P2.7 Input */
	LCD_DIR(0);		   				           				 /* Interface B->A */
	LCD_EN(0);	                               /* Enable 2B->2A */
	wait_delay(30);							   						 /* delay some times */
	value = LPC_GPIO2->FIOPIN0;                /* Read D8..D15 */
	LCD_EN(1);	                               /* Enable 1B->1A */
	wait_delay(30);							   						 /* delay some times */
	value = (value << 8) | LPC_GPIO2->FIOPIN0; /* Read D0..D7 */
	LCD_DIR(1);
	return  value;
}

/*******************************************************************************
* Function Name  : LCD_WriteIndex
* Description    : LCDÐ´¼Ä´æÆ÷µØÖ·
* Input          : - index: ¼Ä´æÆ÷µØÖ·
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) void LCD_WriteIndex(uint16_t index)
{
	LCD_CS(0);
	LCD_RS(0);
	LCD_RD(1);
	LCD_Send( index ); 
	wait_delay(22);	
	LCD_WR(0);  
	wait_delay(1);
	LCD_WR(1);
	LCD_CS(1);
}

/*******************************************************************************
* Function Name  : LCD_WriteData
* Description    : LCDÐ´¼Ä´æÆ÷Êý¾Ý
* Input          : - index: ¼Ä´æÆ÷Êý¾Ý
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) void LCD_WriteData(uint16_t data)
{				
	LCD_CS(0);
	LCD_RS(1);   
	LCD_Send( data );
	LCD_WR(0);     
	wait_delay(1);
	LCD_WR(1);
	LCD_CS(1);
}

/*******************************************************************************
* Function Name  : LCD_ReadData
* Description    : ¶ÁÈ¡¿ØÖÆÆ÷Êý¾Ý
* Input          : None
* Output         : None
* Return         : ·µ»Ø¶ÁÈ¡µ½µÄÊý¾Ý
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) uint16_t LCD_ReadData(void)
{ 
	uint16_t value;
	
	LCD_CS(0);
	LCD_RS(1);
	LCD_WR(1);
	LCD_RD(0);
	value = LCD_Read();
	
	LCD_RD(1);
	LCD_CS(1);
	
	return value;
}

/*******************************************************************************
* Function Name  : LCD_WriteReg
* Description    : Writes to the selected LCD register.
* Input          : - LCD_Reg: address of the selected register.
*                  - LCD_RegValue: value to write to the selected register.
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) void LCD_WriteReg(uint16_t LCD_Reg,uint16_t LCD_RegValue)
{ 
	/* Write 16-bit Index, then Write Reg */  
	LCD_WriteIndex(LCD_Reg);         
	/* Write 16-bit Reg */
	LCD_WriteData(LCD_RegValue);  
}

/*******************************************************************************
* Function Name  : LCD_WriteReg
* Description    : Reads the selected LCD Register.
* Input          : None
* Output         : None
* Return         : LCD Register Value.
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) uint16_t LCD_ReadReg(uint16_t LCD_Reg)
{
	uint16_t LCD_RAM;
	
	/* Write 16-bit Index (then Read Reg) */
	LCD_WriteIndex(LCD_Reg);
	/* Read 16-bit Reg */
	LCD_RAM = LCD_ReadData();      	
	return LCD_RAM;
}

/*******************************************************************************
* Function Name  : LCD_SetCursor
* Description    : Sets the cursor position.
* Input          : - Xpos: specifies the X position.
*                  - Ypos: specifies the Y position. 
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static void LCD_SetCursor(uint16_t Xpos,uint16_t Ypos)
{
    #if  ( DISP_ORIENTATION == 90 ) || ( DISP_ORIENTATION == 270 )
	
 	uint16_t temp = Xpos;

			 Xpos = Ypos;
			 Ypos = ( MAX_X - 1 ) - temp;  

	#elif  ( DISP_ORIENTATION == 0 ) || ( DISP_ORIENTATION == 180 )
		
	#endif

  switch( LCD_Code )
  {
     default:		 /* 0x9320 0x9325 0x9328 0x9331 0x5408 0x1505 0x0505 0x7783 0x4531 0x4535 */
          LCD_WriteReg(0x0020, Xpos );     
          LCD_WriteReg(0x0021, Ypos );     
	      break; 

     case SSD1298: 	 /* 0x8999 */
     case SSD1289:   /* 0x8989 */
	      LCD_WriteReg(0x004e, Xpos );      
          LCD_WriteReg(0x004f, Ypos );          
	      break;  

     case HX8346A: 	 /* 0x0046 */
     case HX8347A: 	 /* 0x0047 */
     case HX8347D: 	 /* 0x0047 */
	      LCD_WriteReg(0x02, Xpos>>8 );                                                  
	      LCD_WriteReg(0x03, Xpos );  

	      LCD_WriteReg(0x06, Ypos>>8 );                           
	      LCD_WriteReg(0x07, Ypos );    
	
	      break;     
     case SSD2119:	 /* 3.5 LCD 0x9919 */
	      break; 
  }
}

/*******************************************************************************
* Function Name  : LCD_Delay
* Description    : Delay Time
* Input          : - nCount: Delay Time
* Output         : None
* Return         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static void delay_ms(uint16_t ms)    
{ 
	volatile uint16_t i,j; 
	for( i = 0; i < ms; i++ )
	{ 
		for( j = 0; j < 1141; j++ );
	}
} 


/*******************************************************************************
* Function Name  : LCD_Initializtion
* Description    : Initialize TFT Controller.
* Input          : None
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
void LCD_Initialization(void)
{
	uint16_t DeviceCode;
	
	LCD_Configuration();
	delay_ms(100);
	DeviceCode = LCD_ReadReg(0x0000);		/* ¶ÁÈ¡ÆÁID	*/	
	
	if( DeviceCode == 0x9325 || DeviceCode == 0x9328 )	
	{
		LCD_Code = ILI9325;
		LCD_WriteReg(0x00e7,0x0010);      
		LCD_WriteReg(0x0000,0x0001);  	/* start internal osc */
		LCD_WriteReg(0x0001,0x0100);     
		LCD_WriteReg(0x0002,0x0700); 	/* power on sequence */
		LCD_WriteReg(0x0003,(1<<12)|(1<<5)|(1<<4)|(0<<3) ); 	/* importance */
		LCD_WriteReg(0x0004,0x0000);                                   
		LCD_WriteReg(0x0008,0x0207);	           
		LCD_WriteReg(0x0009,0x0000);         
		LCD_WriteReg(0x000a,0x0000); 	/* display setting */        
		LCD_WriteReg(0x000c,0x0001);	/* display setting */        
		LCD_WriteReg(0x000d,0x0000); 			        
		LCD_WriteReg(0x000f,0x0000);
		/* Power On sequence */
		LCD_WriteReg(0x0010,0x0000);   
		LCD_WriteReg(0x0011,0x0007);
		LCD_WriteReg(0x0012,0x0000);                                                                 
		LCD_WriteReg(0x0013,0x0000);                 
		delay_ms(50);  /* delay 50 ms */		
		LCD_WriteReg(0x0010,0x1590);   
		LCD_WriteReg(0x0011,0x0227);
		delay_ms(50);  /* delay 50 ms */		
		LCD_WriteReg(0x0012,0x009c);                  
		delay_ms(50);  /* delay 50 ms */		
		LCD_WriteReg(0x0013,0x1900);   
		LCD_WriteReg(0x0029,0x0023);
		LCD_WriteReg(0x002b,0x000e);
		delay_ms(50);  /* delay 50 ms */		
		LCD_WriteReg(0x0020,0x0000);                                                            
		LCD_WriteReg(0x0021,0x0000);           
		delay_ms(50);  /* delay 50 ms */		
		LCD_WriteReg(0x0030,0x0007); 
		LCD_WriteReg(0x0031,0x0707);   
		LCD_WriteReg(0x0032,0x0006);
		LCD_WriteReg(0x0035,0x0704);
		LCD_WriteReg(0x0036,0x1f04); 
		LCD_WriteReg(0x0037,0x0004);
		LCD_WriteReg(0x0038,0x0000);        
		LCD_WriteReg(0x0039,0x0706);     
		LCD_WriteReg(0x003c,0x0701);
		LCD_WriteReg(0x003d,0x000f);
		delay_ms(50);  /* delay 50 ms */		
		LCD_WriteReg(0x0050,0x0000);        
		LCD_WriteReg(0x0051,0x00ef);   
		LCD_WriteReg(0x0052,0x0000);     
		LCD_WriteReg(0x0053,0x013f);
		LCD_WriteReg(0x0060,0xa700);        
		LCD_WriteReg(0x0061,0x0001); 
		LCD_WriteReg(0x006a,0x0000);
		LCD_WriteReg(0x0080,0x0000);
		LCD_WriteReg(0x0081,0x0000);
		LCD_WriteReg(0x0082,0x0000);
		LCD_WriteReg(0x0083,0x0000);
		LCD_WriteReg(0x0084,0x0000);
		LCD_WriteReg(0x0085,0x0000);
		  
		LCD_WriteReg(0x0090,0x0010);     
		LCD_WriteReg(0x0092,0x0000);  
		LCD_WriteReg(0x0093,0x0003);
		LCD_WriteReg(0x0095,0x0110);
		LCD_WriteReg(0x0097,0x0000);        
		LCD_WriteReg(0x0098,0x0000);  
		/* display on sequence */    
		LCD_WriteReg(0x0007,0x0133);
		
		LCD_WriteReg(0x0020,0x0000);  /* ÐÐÊ×Ö·0 */                                                          
		LCD_WriteReg(0x0021,0x0000);  /* ÁÐÊ×Ö·0 */     
	}

    delay_ms(50);   /* delay 50 ms */	
}

/*******************************************************************************
* Function Name  : LCD_Clear
* Description    : ½«ÆÁÄ»Ìî³ä³ÉÖ¸¶¨µÄÑÕÉ«£¬ÈçÇåÆÁ£¬ÔòÌî³ä 0xffff
* Input          : - Color: Screen Color
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
void LCD_Clear(uint16_t Color)
{
	uint32_t index;
	
	if( LCD_Code == HX8347D || LCD_Code == HX8347A )
	{
		LCD_WriteReg(0x02,0x00);                                                  
		LCD_WriteReg(0x03,0x00);  
		                
		LCD_WriteReg(0x04,0x00);                           
		LCD_WriteReg(0x05,0xEF);  
		                 
		LCD_WriteReg(0x06,0x00);                           
		LCD_WriteReg(0x07,0x00);    
		               
		LCD_WriteReg(0x08,0x01);                           
		LCD_WriteReg(0x09,0x3F);     
	}
	else
	{	
		LCD_SetCursor(0,0); 
	}	

	LCD_WriteIndex(0x0022);
	for( index = 0; index < MAX_X * MAX_Y; index++ )
	{
		LCD_WriteData(Color);
	}
}

void LCD_Clear_HH(uint16_t Color1, uint16_t Color2)
{
	uint32_t index;
	
	if( LCD_Code == HX8347D || LCD_Code == HX8347A )
	{
		LCD_WriteReg(0x02,0x00);                                                  
		LCD_WriteReg(0x03,0x00);  
		                
		LCD_WriteReg(0x04,0x00);                           
		LCD_WriteReg(0x05,0xEF);  
		                 
		LCD_WriteReg(0x06,0x00);                           
		LCD_WriteReg(0x07,0x00);    
		               
		LCD_WriteReg(0x08,0x01);                           
		LCD_WriteReg(0x09,0x3F);     
	}
	else
	{	
		LCD_SetCursor(0,0); 
	}	

	LCD_WriteIndex(0x0022);
	for( index = 0; index < MAX_X * MAX_Y/2; index++ )
	{
		LCD_WriteData(Color1);
	}
	for( index = 0; index < MAX_X * MAX_Y/2; index++ )
	{
		LCD_WriteData(Color2);
	}
}


/******************************************************************************
* Function Name  : LCD_BGR2RGB
* Description    : RRRRRGGGGGGBBBBB ¸ÄÎª BBBBBGGGGGGRRRRR ¸ñÊ½
* Input          : - color: BRG ÑÕÉ«Öµ  
* Output         : None
* Return         : RGB ÑÕÉ«Öµ
* Attention		 : ÄÚ²¿º¯Êýµ÷ÓÃ
*******************************************************************************/
static uint16_t LCD_BGR2RGB(uint16_t color)
{
	uint16_t  r, g, b, rgb;
	
	b = ( color>>0 )  & 0x1f;
	g = ( color>>5 )  & 0x3f;
	r = ( color>>11 ) & 0x1f;
	
	rgb =  (b<<11) + (g<<5) + (r<<0);
	
	return( rgb );
}

/******************************************************************************
* Function Name  : LCD_GetPoint
* Description    : »ñÈ¡Ö¸¶¨×ù±êµÄÑÕÉ«Öµ
* Input          : - Xpos: Row Coordinate
*                  - Xpos: Line Coordinate 
* Output         : None
* Return         : Screen Color
* Attention		 : None
*******************************************************************************/
uint16_t LCD_GetPoint(uint16_t Xpos,uint16_t Ypos)
{
	uint16_t dummy;
	
	LCD_SetCursor(Xpos,Ypos);
	LCD_WriteIndex(0x0022);  
	
	switch( LCD_Code )
	{
		case ST7781:
		case LGDP4531:
		case LGDP4535:
		case SSD1289:
		case SSD1298:
             dummy = LCD_ReadData();   /* Empty read */
             dummy = LCD_ReadData(); 	
 		     return  dummy;	      
	    case HX8347A:
	    case HX8347D:
             {
		        uint8_t red,green,blue;
				
				dummy = LCD_ReadData();   /* Empty read */

		        red = LCD_ReadData() >> 3; 
                green = LCD_ReadData() >> 2; 
                blue = LCD_ReadData() >> 3; 
                dummy = (uint16_t) ( ( red<<11 ) | ( green << 5 ) | blue ); 
		     }	
	         return  dummy;

        default:	/* 0x9320 0x9325 0x9328 0x9331 0x5408 0x1505 0x0505 0x9919 */
             dummy = LCD_ReadData();   /* Empty read */
             dummy = LCD_ReadData(); 	
 		     return  LCD_BGR2RGB( dummy );
	}
}

/******************************************************************************
* Function Name  : LCD_SetPoint
* Description    : ÔÚÖ¸¶¨×ù±ê»­µã
* Input          : - Xpos: Row Coordinate
*                  - Ypos: Line Coordinate 
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
void LCD_SetPoint(uint16_t Xpos,uint16_t Ypos,uint16_t point)
{
	if( Xpos >= MAX_X || Ypos >= MAX_Y )
	{
		return;
	}
	LCD_SetCursor(Xpos,Ypos);
	LCD_WriteReg(0x0022,point);
}

/******************************************************************************
* Function Name  : LCD_PutChar
* Description    : ½«LcdÆÁÉÏÈÎÒâÎ»ÖÃÏÔÊ¾Ò»¸ö×Ö·û
* Input          : 	- Xpos: Ë®Æ½×ø±ê 
*                  	- Ypos: ´¹Ö±×ø±ê  
*				   					- ASCI: ÏÔÊ¾µÄ×Ö·û
*				   					- charColor: ×Ö·ûÑÕÉ«   
*				   					- bkColor: ±³¾°ÑÕÉ« 
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
void LCD_PutChar(uint16_t Xpos, uint16_t Ypos, char ASCI,
                 uint16_t charColor, uint16_t bkColor)
{
    uint16_t i, j;
    uint8_t buffer[16], tmp_char;

    GetASCIICode(buffer, (uint8_t)ASCI);

    for (i = 0u; i < 16u; i++)
    {
        if ((uint32_t)Ypos + i >= MAX_Y)
        {
            break;
        }

        tmp_char = buffer[i];

        for (j = 0u; j < 8u; j++)
        {
            if ((uint32_t)Xpos + j >= MAX_X)
            {
                break;
            }

            if (((tmp_char >> (7u - j)) & 0x01u) == 0x01u)
            {
#ifdef UI_TRANSPARENT
                if (charColor == UI_TRANSPARENT)
                {
                    continue;
                }
#endif
                LCD_SetPoint((uint16_t)(Xpos + j), (uint16_t)(Ypos + i), charColor);
            }
            else
            {
#ifdef UI_TRANSPARENT
                if (bkColor == UI_TRANSPARENT)
                {
                    continue;
                }
#endif
                LCD_SetPoint((uint16_t)(Xpos + j), (uint16_t)(Ypos + i), bkColor);
            }
        }
    }
}

/******************************************************************************
* Function Name  : LCD_DrawLine
* Description    : Bresenham's line algorithm
* Input          : 	- x1: AµãÐÐ×ù±ê
*                  	- y1: AµãÁÐ×ù±ê 
*				   					- x2: BµãÐÐ×ù±ê
*				   					- y2: BµãÁÐ×ù±ê 
*				   					- color: ÏßÑÕÉ«
* Output         : None
* Return         : None
* Attention		 	 : None
*******************************************************************************/	 
void LCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
#ifdef UI_TRANSPARENT
		if (color == UI_TRANSPARENT) return;
#endif
	
    short dx, dy;
    short temp;

    if (x0 > x1)
    {
        temp = x1;
        x1 = x0;
        x0 = temp;
    }
    if (y0 > y1)
    {
        temp = y1;
        y1 = y0;
        y0 = temp;
    }

    dx = x1 - x0;
    dy = y1 - y0;

    /* Linea verticale */
    if (dx == 0)
    {
        do
        {
            LCD_SetPoint(x0, y0, color);
            y0++;
        } while (y1 >= y0);
        return;
    }

    /* Linea orizzontale */
    if (dy == 0)
    {
        uint16_t count = x1 - x0 + 1;
        LCD_SetCursor(x0, y0);
        LCD_WriteIndex(0x0022);
        while (count--)
        {
            LCD_WriteData(color);
        }
        return;
    }

    /* Algoritmo di Bresenham */
    if (dx > dy)
    {
        temp = 2 * dy - dx;
        while (x0 != x1)
        {
            LCD_SetPoint(x0, y0, color);
            x0++;
            if (temp > 0)
            {
                y0++;
                temp += 2 * dy - 2 * dx;
            }
            else
            {
                temp += 2 * dy;
            }
        }
        LCD_SetPoint(x0, y0, color);
    }
    else
    {
        temp = 2 * dx - dy;
        while (y0 != y1)
        {
            LCD_SetPoint(x0, y0, color);
            y0++;
            if (temp > 0)
            {
                x0++;
                temp += 2 * dy - 2 * dx;
            }
            else
            {
                temp += 2 * dy;
            }
        }
        LCD_SetPoint(x0, y0, color);
    }
}

/******************************************************************************
* MySTUFF (Ignora DISP_ORIENTATION)
*******************************************************************************/

#ifndef SIMULATOR
static void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    if (x1 >= MAX_X) x1 = MAX_X - 1;
    if (y1 >= MAX_Y) y1 = MAX_Y - 1;
    if (x0 > x1 || y0 > y1) return;

    if (LCD_Code == HX8347D || LCD_Code == HX8347A)
    {
        LCD_WriteReg(0x02, x0 >> 8);
        LCD_WriteReg(0x03, x0 & 0xFF);
        LCD_WriteReg(0x04, x1 >> 8);
        LCD_WriteReg(0x05, x1 & 0xFF);
        LCD_WriteReg(0x06, y0 >> 8);
        LCD_WriteReg(0x07, y0 & 0xFF);
        LCD_WriteReg(0x08, y1 >> 8);
        LCD_WriteReg(0x09, y1 & 0xFF);
    }
    else if (LCD_Code == SSD1289 || LCD_Code == SSD1298)
    {
        LCD_WriteReg(0x0044, (x1 << 8) | x0);
        LCD_WriteReg(0x0045, y0);
        LCD_WriteReg(0x0046, y1);
    }
    else /* ILI9325, ILI9328, ILI9320, SPFD5408B, ecc. */
    {
        LCD_WriteReg(0x0050, x0);
        LCD_WriteReg(0x0051, x1);
        LCD_WriteReg(0x0052, y0);
        LCD_WriteReg(0x0053, y1);
    }
}
#endif

void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{

#ifdef UI_TRANSPARENT
		if (color == UI_TRANSPARENT) return;
#endif
	
#ifdef SIMULATOR
    uint16_t i, j;
#else
    uint32_t i, total;
#endif

    if (w == 0 || h == 0 || x >= MAX_X || y >= MAX_Y)
    {
        return;
    }
    if (w > MAX_X - x) w = MAX_X - x;
    if (h > MAX_Y - y) h = MAX_Y - y;

#ifdef SIMULATOR
    for (j = 0; j < h; j++)
    {
        LCD_SetCursor(x, y + j);
        LCD_WriteIndex(0x0022);
        for (i = 0; i < w; i++)
        {
            LCD_WriteData(color);
        }
    }
#else
    LCD_SetWindow(x, y, x + w - 1, y + h - 1);
    LCD_SetCursor(x, y);
    LCD_WriteIndex(0x0022);

    total = (uint32_t)w * h;
    for (i = 0; i < total; i++)
    {
        LCD_WriteData(color);
    }

    if (!(x == 0 && y == 0 && w == MAX_X && h == MAX_Y))
    {
        LCD_SetWindow(0, 0, MAX_X - 1, MAX_Y - 1);
    }
#endif
}

void LCD_DrawSprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *sprite)
{
    uint16_t start_row, end_row;
    uint16_t start_col, end_col;
    uint16_t dst_x, dst_y;
    uint16_t draw_w, draw_h;
    uint16_t row, col;
    uint8_t in_stream;

    if (sprite == NULL || w == 0u || h == 0u)
    {
        return;
    }

    /* Rigetto rapido se lo sprite è completamente fuori dallo schermo */
    if (x + (int32_t)w <= 0 || x >= (int32_t)MAX_X ||
        y + (int32_t)h <= 0 || y >= (int32_t)MAX_Y)
    {
        return;
    }

    /* Clipping sui 4 bordi dello schermo */
    start_col = (x < 0) ? (uint16_t)(-x) : 0u;
    start_row = (y < 0) ? (uint16_t)(-y) : 0u;

    end_col = (x + (int32_t)w > (int32_t)MAX_X)
              ? (uint16_t)((int32_t)MAX_X - x)
              : w;

    end_row = (y + (int32_t)h > (int32_t)MAX_Y)
              ? (uint16_t)((int32_t)MAX_Y - y)
              : h;

    dst_x  = (uint16_t)(x + (int32_t)start_col);
    dst_y  = (uint16_t)(y + (int32_t)start_row);
    draw_w = end_col - start_col;
    draw_h = end_row - start_row;

    if (draw_w == 0u || draw_h == 0u)
    {
        return;
    }

#ifdef SIMULATOR
    for (row = start_row; row < end_row; row++)
    {
        const uint16_t *row_ptr = &sprite[(uint32_t)row * w];
        uint16_t py = (uint16_t)(y + (int32_t)row);
        in_stream = 0u;

        for (col = start_col; col < end_col; col++)
        {
            uint16_t color = row_ptr[col];

#ifdef UI_TRANSPARENT
            if (color == UI_TRANSPARENT)
            {
                in_stream = 0u;
                continue;
            }
#endif
            if (!in_stream)
            {
                LCD_SetCursor((uint16_t)(x + (int32_t)col), py);
                LCD_WriteIndex(0x0022);
                in_stream = 1u;
            }
            LCD_WriteData(color);
        }
    }
#else
    in_stream = 0u;
    LCD_SetWindow(dst_x, dst_y, dst_x + draw_w - 1u, dst_y + draw_h - 1u);

    for (row = start_row; row < end_row; row++)
    {
        const uint16_t *row_ptr = &sprite[(uint32_t)row * w];
        uint16_t py = (uint16_t)(y + (int32_t)row);

        for (col = start_col; col < end_col; col++)
        {
            uint16_t color = row_ptr[col];

#ifdef UI_TRANSPARENT
            if (color == UI_TRANSPARENT)
            {
                in_stream = 0u;
                continue;
            }
#endif
            if (!in_stream)
            {
                LCD_SetCursor((uint16_t)(x + (int32_t)col), py);
                LCD_WriteIndex(0x0022);
                in_stream = 1u;
            }
            LCD_WriteData(color);
        }
    }

    if (!(dst_x == 0u && dst_y == 0u && draw_w == MAX_X && draw_h == MAX_Y))
    {
        LCD_SetWindow(0u, 0u, MAX_X - 1u, MAX_Y - 1u);
    }
#endif
}

/*********************************************************************************************************
      END FILE
*********************************************************************************************************/
