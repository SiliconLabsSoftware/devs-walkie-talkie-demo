#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

// $[CMU]
// CMU CLKOUT1 on PD11
#ifndef CMU_CLKOUT1_PORT                        
#define CMU_CLKOUT1_PORT                         SL_GPIO_PORT_D
#endif
#ifndef CMU_CLKOUT1_PIN                         
#define CMU_CLKOUT1_PIN                          11
#endif

// [CMU]$

// $[LFXO]
// [LFXO]$

// $[PRS.ASYNCH0]
// [PRS.ASYNCH0]$

// $[PRS.ASYNCH1]
// [PRS.ASYNCH1]$

// $[PRS.ASYNCH2]
// [PRS.ASYNCH2]$

// $[PRS.ASYNCH3]
// [PRS.ASYNCH3]$

// $[PRS.ASYNCH4]
// [PRS.ASYNCH4]$

// $[PRS.ASYNCH5]
// [PRS.ASYNCH5]$

// $[PRS.ASYNCH6]
// [PRS.ASYNCH6]$

// $[PRS.ASYNCH7]
// [PRS.ASYNCH7]$

// $[PRS.ASYNCH8]
// [PRS.ASYNCH8]$

// $[PRS.ASYNCH9]
// [PRS.ASYNCH9]$

// $[PRS.ASYNCH10]
// [PRS.ASYNCH10]$

// $[PRS.ASYNCH11]
// PRS ASYNCH11 on PD00
#ifndef PRS_ASYNCH11_PORT                       
#define PRS_ASYNCH11_PORT                        SL_GPIO_PORT_D
#endif
#ifndef PRS_ASYNCH11_PIN                        
#define PRS_ASYNCH11_PIN                         0
#endif

// [PRS.ASYNCH11]$

// $[PRS.SYNCH0]
// [PRS.SYNCH0]$

// $[PRS.SYNCH1]
// [PRS.SYNCH1]$

// $[PRS.SYNCH2]
// [PRS.SYNCH2]$

// $[PRS.SYNCH3]
// [PRS.SYNCH3]$

// $[GPIO]
// GPIO EM4WU0 on PA05
#ifndef GPIO_EM4WU0_PORT                        
#define GPIO_EM4WU0_PORT                         SL_GPIO_PORT_A
#endif
#ifndef GPIO_EM4WU0_PIN                         
#define GPIO_EM4WU0_PIN                          5
#endif

// GPIO EM4WU4 on PB03
#ifndef GPIO_EM4WU4_PORT                        
#define GPIO_EM4WU4_PORT                         SL_GPIO_PORT_B
#endif
#ifndef GPIO_EM4WU4_PIN                         
#define GPIO_EM4WU4_PIN                          3
#endif

// GPIO EM4WU6 on PC00
#ifndef GPIO_EM4WU6_PORT                        
#define GPIO_EM4WU6_PORT                         SL_GPIO_PORT_C
#endif
#ifndef GPIO_EM4WU6_PIN                         
#define GPIO_EM4WU6_PIN                          0
#endif

// GPIO EM4WU7 on PC05
#ifndef GPIO_EM4WU7_PORT                        
#define GPIO_EM4WU7_PORT                         SL_GPIO_PORT_C
#endif
#ifndef GPIO_EM4WU7_PIN                         
#define GPIO_EM4WU7_PIN                          5
#endif

// GPIO EM4WU8 on PC07
#ifndef GPIO_EM4WU8_PORT                        
#define GPIO_EM4WU8_PORT                         SL_GPIO_PORT_C
#endif
#ifndef GPIO_EM4WU8_PIN                         
#define GPIO_EM4WU8_PIN                          7
#endif

// GPIO EM4WU9 on PD02
#ifndef GPIO_EM4WU9_PORT                        
#define GPIO_EM4WU9_PORT                         SL_GPIO_PORT_D
#endif
#ifndef GPIO_EM4WU9_PIN                         
#define GPIO_EM4WU9_PIN                          2
#endif

// GPIO SWCLK on PA01
#ifndef GPIO_SWCLK_PORT                         
#define GPIO_SWCLK_PORT                          SL_GPIO_PORT_A
#endif
#ifndef GPIO_SWCLK_PIN                          
#define GPIO_SWCLK_PIN                           1
#endif

// GPIO SWDIO on PA02
#ifndef GPIO_SWDIO_PORT                         
#define GPIO_SWDIO_PORT                          SL_GPIO_PORT_A
#endif
#ifndef GPIO_SWDIO_PIN                          
#define GPIO_SWDIO_PIN                           2
#endif

// GPIO SWV on PA03
#ifndef GPIO_SWV_PORT                           
#define GPIO_SWV_PORT                            SL_GPIO_PORT_A
#endif
#ifndef GPIO_SWV_PIN                            
#define GPIO_SWV_PIN                             3
#endif

// [GPIO]$

// $[TIMER0]
// [TIMER0]$

// $[TIMER1]
// [TIMER1]$

// $[TIMER2]
// [TIMER2]$

// $[TIMER3]
// [TIMER3]$

// $[TIMER4]
// [TIMER4]$

// $[USART0]
// USART0 CLK on PD13
#ifndef USART0_CLK_PORT                         
#define USART0_CLK_PORT                          SL_GPIO_PORT_D
#endif
#ifndef USART0_CLK_PIN                          
#define USART0_CLK_PIN                           13
#endif

// USART0 CS on PD12
#ifndef USART0_CS_PORT                          
#define USART0_CS_PORT                           SL_GPIO_PORT_D
#endif
#ifndef USART0_CS_PIN                           
#define USART0_CS_PIN                            12
#endif

// USART0 RX on PD15
#ifndef USART0_RX_PORT                          
#define USART0_RX_PORT                           SL_GPIO_PORT_D
#endif
#ifndef USART0_RX_PIN                           
#define USART0_RX_PIN                            15
#endif

// USART0 TX on PD14
#ifndef USART0_TX_PORT                          
#define USART0_TX_PORT                           SL_GPIO_PORT_D
#endif
#ifndef USART0_TX_PIN                           
#define USART0_TX_PIN                            14
#endif

// [USART0]$

// $[I2C1]
// [I2C1]$

// $[EUSART1]
// EUSART1 CS on PC04
#ifndef EUSART1_CS_PORT                         
#define EUSART1_CS_PORT                          SL_GPIO_PORT_C
#endif
#ifndef EUSART1_CS_PIN                          
#define EUSART1_CS_PIN                           4
#endif

// EUSART1 RX on PC02
#ifndef EUSART1_RX_PORT                         
#define EUSART1_RX_PORT                          SL_GPIO_PORT_C
#endif
#ifndef EUSART1_RX_PIN                          
#define EUSART1_RX_PIN                           2
#endif

// EUSART1 SCLK on PC03
#ifndef EUSART1_SCLK_PORT                       
#define EUSART1_SCLK_PORT                        SL_GPIO_PORT_C
#endif
#ifndef EUSART1_SCLK_PIN                        
#define EUSART1_SCLK_PIN                         3
#endif

// EUSART1 TX on PC01
#ifndef EUSART1_TX_PORT                         
#define EUSART1_TX_PORT                          SL_GPIO_PORT_C
#endif
#ifndef EUSART1_TX_PIN                          
#define EUSART1_TX_PIN                           1
#endif

// [EUSART1]$

// $[EUSART2]
// EUSART2 CS on PD10
#ifndef EUSART2_CS_PORT                         
#define EUSART2_CS_PORT                          SL_GPIO_PORT_D
#endif
#ifndef EUSART2_CS_PIN                          
#define EUSART2_CS_PIN                           10
#endif

// EUSART2 SCLK on PD08
#ifndef EUSART2_SCLK_PORT                       
#define EUSART2_SCLK_PORT                        SL_GPIO_PORT_D
#endif
#ifndef EUSART2_SCLK_PIN                        
#define EUSART2_SCLK_PIN                         8
#endif

// EUSART2 TX on PD07
#ifndef EUSART2_TX_PORT                         
#define EUSART2_TX_PORT                          SL_GPIO_PORT_D
#endif
#ifndef EUSART2_TX_PIN                          
#define EUSART2_TX_PIN                           7
#endif

// [EUSART2]$

// $[LCD]
// [LCD]$

// $[KEYSCAN]
// [KEYSCAN]$

// $[LETIMER0]
// [LETIMER0]$

// $[IADC0]
// IADC0 SCAN0POS on PA08
#ifndef IADC0_SCAN0POS_PORT                     
#define IADC0_SCAN0POS_PORT                      SL_GPIO_PORT_A
#endif
#ifndef IADC0_SCAN0POS_PIN                      
#define IADC0_SCAN0POS_PIN                       8
#endif

// IADC0 SCAN1POS on PA13
#ifndef IADC0_SCAN1POS_PORT                     
#define IADC0_SCAN1POS_PORT                      SL_GPIO_PORT_A
#endif
#ifndef IADC0_SCAN1POS_PIN                      
#define IADC0_SCAN1POS_PIN                       13
#endif

// IADC0 SCAN2POS on PD05
#ifndef IADC0_SCAN2POS_PORT                     
#define IADC0_SCAN2POS_PORT                      SL_GPIO_PORT_D
#endif
#ifndef IADC0_SCAN2POS_PIN                      
#define IADC0_SCAN2POS_PIN                       5
#endif

// [IADC0]$

// $[ACMP0]
// [ACMP0]$

// $[ACMP1]
// [ACMP1]$

// $[VDAC0]
// VDAC0 CH0_MAIN_OUT on PB00
#ifndef VDAC0_CH0_MAIN_OUT_PORT                 
#define VDAC0_CH0_MAIN_OUT_PORT                  SL_GPIO_PORT_B
#endif
#ifndef VDAC0_CH0_MAIN_OUT_PIN                  
#define VDAC0_CH0_MAIN_OUT_PIN                   0
#endif

// VDAC0 CH1_MAIN_OUT on PB01
#ifndef VDAC0_CH1_MAIN_OUT_PORT                 
#define VDAC0_CH1_MAIN_OUT_PORT                  SL_GPIO_PORT_B
#endif
#ifndef VDAC0_CH1_MAIN_OUT_PIN                  
#define VDAC0_CH1_MAIN_OUT_PIN                   1
#endif

// [VDAC0]$

// $[PCNT0]
// [PCNT0]$

// $[LESENSE]
// [LESENSE]$

// $[I2C0]
// I2C0 SCL on PA06
#ifndef I2C0_SCL_PORT                           
#define I2C0_SCL_PORT                            SL_GPIO_PORT_A
#endif
#ifndef I2C0_SCL_PIN                            
#define I2C0_SCL_PIN                             6
#endif

// I2C0 SDA on PA07
#ifndef I2C0_SDA_PORT                           
#define I2C0_SDA_PORT                            SL_GPIO_PORT_A
#endif
#ifndef I2C0_SDA_PIN                            
#define I2C0_SDA_PIN                             7
#endif

// [I2C0]$

// $[EUSART0]
// EUSART0 RX on PA14
#ifndef EUSART0_RX_PORT                         
#define EUSART0_RX_PORT                          SL_GPIO_PORT_A
#endif
#ifndef EUSART0_RX_PIN                          
#define EUSART0_RX_PIN                           14
#endif

// EUSART0 TX on PA04
#ifndef EUSART0_TX_PORT                         
#define EUSART0_TX_PORT                          SL_GPIO_PORT_A
#endif
#ifndef EUSART0_TX_PIN                          
#define EUSART0_TX_PIN                           4
#endif

// [EUSART0]$

// $[PTI]
// [PTI]$

// $[MODEM]
// [MODEM]$

// $[CUSTOM_PIN_NAME]
#ifndef VCDM_PWM_PORT                           
#define VCDM_PWM_PORT                            SL_GPIO_PORT_A
#endif
#ifndef VCDM_PWM_PIN                            
#define VCDM_PWM_PIN                             0
#endif

#ifndef FG28_UART_TX_PORT                       
#define FG28_UART_TX_PORT                        SL_GPIO_PORT_A
#endif
#ifndef FG28_UART_TX_PIN                        
#define FG28_UART_TX_PIN                         4
#endif

#ifndef VCNL_INT_PORT                           
#define VCNL_INT_PORT                            SL_GPIO_PORT_A
#endif
#ifndef VCNL_INT_PIN                            
#define VCNL_INT_PIN                             5
#endif

#ifndef MIC_AIN_PORT                            
#define MIC_AIN_PORT                             SL_GPIO_PORT_A
#endif
#ifndef MIC_AIN_PIN                             
#define MIC_AIN_PIN                              8
#endif

#ifndef LED_R_PORT                              
#define LED_R_PORT                               SL_GPIO_PORT_A
#endif
#ifndef LED_R_PIN                               
#define LED_R_PIN                                9
#endif

#ifndef LED_G_PORT                              
#define LED_G_PORT                               SL_GPIO_PORT_A
#endif
#ifndef LED_G_PIN                               
#define LED_G_PIN                                10
#endif

#ifndef LED_B_PORT                              
#define LED_B_PORT                               SL_GPIO_PORT_A
#endif
#ifndef LED_B_PIN                               
#define LED_B_PIN                                11
#endif

#ifndef LCD_TP_INT_PORT                         
#define LCD_TP_INT_PORT                          SL_GPIO_PORT_A
#endif
#ifndef LCD_TP_INT_PIN                          
#define LCD_TP_INT_PIN                           12
#endif

#ifndef MICDET_PORT                             
#define MICDET_PORT                              SL_GPIO_PORT_A
#endif
#ifndef MICDET_PIN                              
#define MICDET_PIN                               13
#endif

#ifndef FG28_UART_RX_PORT                       
#define FG28_UART_RX_PORT                        SL_GPIO_PORT_A
#endif
#ifndef FG28_UART_RX_PIN                        
#define FG28_UART_RX_PIN                         14
#endif

#ifndef DACL_PORT                               
#define DACL_PORT                                SL_GPIO_PORT_B
#endif
#ifndef DACL_PIN                                
#define DACL_PIN                                 0
#endif

#ifndef DACR_PORT                               
#define DACR_PORT                                SL_GPIO_PORT_B
#endif
#ifndef DACR_PIN                                
#define DACR_PIN                                 1
#endif

#ifndef VOLUME_UP_PORT                          
#define VOLUME_UP_PORT                           SL_GPIO_PORT_B
#endif
#ifndef VOLUME_UP_PIN                           
#define VOLUME_UP_PIN                            2
#endif

#ifndef FUSE_G_ALRT_PORT                        
#define FUSE_G_ALRT_PORT                         SL_GPIO_PORT_B
#endif
#ifndef FUSE_G_ALRT_PIN                         
#define FUSE_G_ALRT_PIN                          3
#endif

#ifndef VOLUME_DOWN_PORT                        
#define VOLUME_DOWN_PORT                         SL_GPIO_PORT_B
#endif
#ifndef VOLUME_DOWN_PIN                         
#define VOLUME_DOWN_PIN                          4
#endif

#ifndef SW_VC_PORT                              
#define SW_VC_PORT                               SL_GPIO_PORT_B
#endif
#ifndef SW_VC_PIN                               
#define SW_VC_PIN                                5
#endif

#ifndef PUSH_TALK_PORT                          
#define PUSH_TALK_PORT                           SL_GPIO_PORT_C
#endif
#ifndef PUSH_TALK_PIN                           
#define PUSH_TALK_PIN                            0
#endif

#ifndef FLASH_MOSI_PORT                         
#define FLASH_MOSI_PORT                          SL_GPIO_PORT_C
#endif
#ifndef FLASH_MOSI_PIN                          
#define FLASH_MOSI_PIN                           1
#endif

#ifndef FLASH_MISO_PORT                         
#define FLASH_MISO_PORT                          SL_GPIO_PORT_C
#endif
#ifndef FLASH_MISO_PIN                          
#define FLASH_MISO_PIN                           2
#endif

#ifndef FLASH_SCLK_PORT                         
#define FLASH_SCLK_PORT                          SL_GPIO_PORT_C
#endif
#ifndef FLASH_SCLK_PIN                          
#define FLASH_SCLK_PIN                           3
#endif

#ifndef FLASH_CS_PORT                           
#define FLASH_CS_PORT                            SL_GPIO_PORT_C
#endif
#ifndef FLASH_CS_PIN                            
#define FLASH_CS_PIN                             4
#endif

#ifndef A_INT1_PORT                             
#define A_INT1_PORT                              SL_GPIO_PORT_C
#endif
#ifndef A_INT1_PIN                              
#define A_INT1_PIN                               5
#endif

#ifndef TAS2505_RST_PORT                        
#define TAS2505_RST_PORT                         SL_GPIO_PORT_C
#endif
#ifndef TAS2505_RST_PIN                         
#define TAS2505_RST_PIN                          6
#endif

#ifndef POWER_BUTTON_PORT                       
#define POWER_BUTTON_PORT                        SL_GPIO_PORT_C
#endif
#ifndef POWER_BUTTON_PIN                        
#define POWER_BUTTON_PIN                         7
#endif

#ifndef FLASH_PWR_PORT                          
#define FLASH_PWR_PORT                           SL_GPIO_PORT_C
#endif
#ifndef FLASH_PWR_PIN                           
#define FLASH_PWR_PIN                            8
#endif

#ifndef MICBIAS_EN_PORT                         
#define MICBIAS_EN_PORT                          SL_GPIO_PORT_C
#endif
#ifndef MICBIAS_EN_PIN                          
#define MICBIAS_EN_PIN                           9
#endif

#ifndef POWER_PWR_PORT                          
#define POWER_PWR_PORT                           SL_GPIO_PORT_C
#endif
#ifndef POWER_PWR_PIN                           
#define POWER_PWR_PIN                            10
#endif

#ifndef VCONTROL_PORT                           
#define VCONTROL_PORT                            SL_GPIO_PORT_C
#endif
#ifndef VCONTROL_PIN                            
#define VCONTROL_PIN                             11
#endif

#ifndef DISP_BACKLIGHT_PORT                     
#define DISP_BACKLIGHT_PORT                      SL_GPIO_PORT_D
#endif
#ifndef DISP_BACKLIGHT_PIN                      
#define DISP_BACKLIGHT_PIN                       0
#endif

#ifndef LCD_PWR_PORT                            
#define LCD_PWR_PORT                             SL_GPIO_PORT_D
#endif
#ifndef LCD_PWR_PIN                             
#define LCD_PWR_PIN                              1
#endif

#ifndef USB_DET_PORT                            
#define USB_DET_PORT                             SL_GPIO_PORT_D
#endif
#ifndef USB_DET_PIN                             
#define USB_DET_PIN                              2
#endif

#ifndef DISP_RESET_PORT                         
#define DISP_RESET_PORT                          SL_GPIO_PORT_D
#endif
#ifndef DISP_RESET_PIN                          
#define DISP_RESET_PIN                           3
#endif

#ifndef TP_RESET_PORT                           
#define TP_RESET_PORT                            SL_GPIO_PORT_D
#endif
#ifndef TP_RESET_PIN                            
#define TP_RESET_PIN                             4
#endif

#ifndef HP_DET_PORT                             
#define HP_DET_PORT                              SL_GPIO_PORT_D
#endif
#ifndef HP_DET_PIN                              
#define HP_DET_PIN                               5
#endif

#ifndef DISP_VSYNC_PORT                         
#define DISP_VSYNC_PORT                          SL_GPIO_PORT_D
#endif
#ifndef DISP_VSYNC_PIN                          
#define DISP_VSYNC_PIN                           6
#endif

#ifndef DISP_SDA_PORT                           
#define DISP_SDA_PORT                            SL_GPIO_PORT_D
#endif
#ifndef DISP_SDA_PIN                            
#define DISP_SDA_PIN                             7
#endif

#ifndef DISP_SCL_PORT                           
#define DISP_SCL_PORT                            SL_GPIO_PORT_D
#endif
#ifndef DISP_SCL_PIN                            
#define DISP_SCL_PIN                             8
#endif

#ifndef DISP_RS_PORT                            
#define DISP_RS_PORT                             SL_GPIO_PORT_D
#endif
#ifndef DISP_RS_PIN                             
#define DISP_RS_PIN                              9
#endif

#ifndef DISP_CS_PORT                            
#define DISP_CS_PORT                             SL_GPIO_PORT_D
#endif
#ifndef DISP_CS_PIN                             
#define DISP_CS_PIN                              10
#endif

#ifndef I2S_MCLK_PORT                           
#define I2S_MCLK_PORT                            SL_GPIO_PORT_D
#endif
#ifndef I2S_MCLK_PIN                            
#define I2S_MCLK_PIN                             11
#endif

#ifndef I2S_LRCLK_PORT                          
#define I2S_LRCLK_PORT                           SL_GPIO_PORT_D
#endif
#ifndef I2S_LRCLK_PIN                           
#define I2S_LRCLK_PIN                            12
#endif

#ifndef I2S_BCLK_PORT                           
#define I2S_BCLK_PORT                            SL_GPIO_PORT_D
#endif
#ifndef I2S_BCLK_PIN                            
#define I2S_BCLK_PIN                             13
#endif

#ifndef I2S_SDO_PORT                            
#define I2S_SDO_PORT                             SL_GPIO_PORT_D
#endif
#ifndef I2S_SDO_PIN                             
#define I2S_SDO_PIN                              14
#endif

#ifndef I2S_SDI_PORT                            
#define I2S_SDI_PORT                             SL_GPIO_PORT_D
#endif
#ifndef I2S_SDI_PIN                             
#define I2S_SDI_PIN                              15
#endif

// [CUSTOM_PIN_NAME]$


#endif // PIN_CONFIG_H


