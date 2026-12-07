#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

// $[CMU]
// [CMU]$

// $[LFXO]
// [LFXO]$

// $[PRS.ASYNCH0]
// [PRS.ASYNCH0]$

// $[PRS.ASYNCH1]
// PRS ASYNCH1 on PA03
#ifndef PRS_ASYNCH1_PORT                        
#define PRS_ASYNCH1_PORT                         SL_GPIO_PORT_A
#endif
#ifndef PRS_ASYNCH1_PIN                         
#define PRS_ASYNCH1_PIN                          3
#endif

// [PRS.ASYNCH1]$

// $[PRS.ASYNCH2]
// [PRS.ASYNCH2]$

// $[PRS.ASYNCH3]
// [PRS.ASYNCH3]$

// $[PRS.ASYNCH4]
// PRS ASYNCH4 on PA00
#ifndef PRS_ASYNCH4_PORT                        
#define PRS_ASYNCH4_PORT                         SL_GPIO_PORT_A
#endif
#ifndef PRS_ASYNCH4_PIN                         
#define PRS_ASYNCH4_PIN                          0
#endif

// [PRS.ASYNCH4]$

// $[PRS.ASYNCH5]
// PRS ASYNCH5 on PB04
#ifndef PRS_ASYNCH5_PORT                        
#define PRS_ASYNCH5_PORT                         SL_GPIO_PORT_B
#endif
#ifndef PRS_ASYNCH5_PIN                         
#define PRS_ASYNCH5_PIN                          4
#endif

// [PRS.ASYNCH5]$

// $[PRS.ASYNCH6]
// [PRS.ASYNCH6]$

// $[PRS.ASYNCH7]
// [PRS.ASYNCH7]$

// $[PRS.ASYNCH8]
// PRS ASYNCH8 on PC05
#ifndef PRS_ASYNCH8_PORT                        
#define PRS_ASYNCH8_PORT                         SL_GPIO_PORT_C
#endif
#ifndef PRS_ASYNCH8_PIN                         
#define PRS_ASYNCH8_PIN                          5
#endif

// [PRS.ASYNCH8]$

// $[PRS.ASYNCH9]
// PRS ASYNCH9 on PC08
#ifndef PRS_ASYNCH9_PORT                        
#define PRS_ASYNCH9_PORT                         SL_GPIO_PORT_C
#endif
#ifndef PRS_ASYNCH9_PIN                         
#define PRS_ASYNCH9_PIN                          8
#endif

// [PRS.ASYNCH9]$

// $[PRS.ASYNCH10]
// PRS ASYNCH10 on PD03
#ifndef PRS_ASYNCH10_PORT                       
#define PRS_ASYNCH10_PORT                        SL_GPIO_PORT_D
#endif
#ifndef PRS_ASYNCH10_PIN                        
#define PRS_ASYNCH10_PIN                         3
#endif

// [PRS.ASYNCH10]$

// $[PRS.ASYNCH11]
// PRS ASYNCH11 on PD04
#ifndef PRS_ASYNCH11_PORT                       
#define PRS_ASYNCH11_PORT                        SL_GPIO_PORT_D
#endif
#ifndef PRS_ASYNCH11_PIN                        
#define PRS_ASYNCH11_PIN                         4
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
// TIMER2 CC0 on PA05
#ifndef TIMER2_CC0_PORT                         
#define TIMER2_CC0_PORT                          SL_GPIO_PORT_A
#endif
#ifndef TIMER2_CC0_PIN                          
#define TIMER2_CC0_PIN                           5
#endif

// [TIMER2]$

// $[TIMER3]
// [TIMER3]$

// $[TIMER4]
// TIMER4 CC0 on PA06
#ifndef TIMER4_CC0_PORT                         
#define TIMER4_CC0_PORT                          SL_GPIO_PORT_A
#endif
#ifndef TIMER4_CC0_PIN                          
#define TIMER4_CC0_PIN                           6
#endif

// [TIMER4]$

// $[TIMER5]
// TIMER5 CC2 on PC02
#ifndef TIMER5_CC2_PORT                         
#define TIMER5_CC2_PORT                          SL_GPIO_PORT_C
#endif
#ifndef TIMER5_CC2_PIN                          
#define TIMER5_CC2_PIN                           2
#endif

// [TIMER5]$

// $[TIMER6]
// TIMER6 CC0 on PA07
#ifndef TIMER6_CC0_PORT                         
#define TIMER6_CC0_PORT                          SL_GPIO_PORT_A
#endif
#ifndef TIMER6_CC0_PIN                          
#define TIMER6_CC0_PIN                           7
#endif

// [TIMER6]$

// $[TIMER7]
// [TIMER7]$

// $[I2C1]
// [I2C1]$

// $[EUSART1]
// EUSART1 RX on PC01
#ifndef EUSART1_RX_PORT                         
#define EUSART1_RX_PORT                          SL_GPIO_PORT_C
#endif
#ifndef EUSART1_RX_PIN                          
#define EUSART1_RX_PIN                           1
#endif

// EUSART1 TX on PC00
#ifndef EUSART1_TX_PORT                         
#define EUSART1_TX_PORT                          SL_GPIO_PORT_C
#endif
#ifndef EUSART1_TX_PIN                          
#define EUSART1_TX_PIN                           0
#endif

// [EUSART1]$

// $[EUSART2]
// [EUSART2]$

// $[EUSART3]
// [EUSART3]$

// $[EUSART4]
// [EUSART4]$

// $[ETAMPDET]
// [ETAMPDET]$

// $[USB]
// [USB]$

// $[LETIMER0]
// [LETIMER0]$

// $[IADC0]
// [IADC0]$

// $[ACMP0]
// [ACMP0]$

// $[ACMP1]
// [ACMP1]$

// $[VDAC0]
// [VDAC0]$

// $[PCNT0]
// [PCNT0]$

// $[LESENSE]
// [LESENSE]$

// $[HFXO0]
// [HFXO0]$

// $[I2C0]
// I2C0 SCL on PB02
#ifndef I2C0_SCL_PORT                           
#define I2C0_SCL_PORT                            SL_GPIO_PORT_B
#endif
#ifndef I2C0_SCL_PIN                            
#define I2C0_SCL_PIN                             2
#endif

// I2C0 SDA on PB03
#ifndef I2C0_SDA_PORT                           
#define I2C0_SDA_PORT                            SL_GPIO_PORT_B
#endif
#ifndef I2C0_SDA_PIN                            
#define I2C0_SDA_PIN                             3
#endif

// [I2C0]$

// $[EUSART0]
// EUSART0 RX on PA09
#ifndef EUSART0_RX_PORT                         
#define EUSART0_RX_PORT                          SL_GPIO_PORT_A
#endif
#ifndef EUSART0_RX_PIN                          
#define EUSART0_RX_PIN                           9
#endif

// EUSART0 TX on PA08
#ifndef EUSART0_TX_PORT                         
#define EUSART0_TX_PORT                          SL_GPIO_PORT_A
#endif
#ifndef EUSART0_TX_PIN                          
#define EUSART0_TX_PIN                           8
#endif

// [EUSART0]$

// $[PTI]
// [PTI]$

// $[MODEM]
// [MODEM]$

// $[CUSTOM_PIN_NAME]
#ifndef RADIO_ACTIVE_PORT                       
#define RADIO_ACTIVE_PORT                        SL_GPIO_PORT_A
#endif
#ifndef RADIO_ACTIVE_PIN                        
#define RADIO_ACTIVE_PIN                         0
#endif

#ifndef _PORT                                   
#define _PORT                                    SL_GPIO_PORT_A
#endif
#ifndef _PIN                                    
#define _PIN                                     1
#endif


#ifndef RX_TIMDET_PORT                          
#define RX_TIMDET_PORT                           SL_GPIO_PORT_A
#endif
#ifndef RX_TIMDET_PIN                           
#define RX_TIMDET_PIN                            3
#endif

#ifndef TX_CALL_PORT                            
#define TX_CALL_PORT                             SL_GPIO_PORT_A
#endif
#ifndef TX_CALL_PIN                             
#define TX_CALL_PIN                              4
#endif

#ifndef I2S_MCLK_PORT                           
#define I2S_MCLK_PORT                            SL_GPIO_PORT_A
#endif
#ifndef I2S_MCLK_PIN                            
#define I2S_MCLK_PIN                             5
#endif

#ifndef I2S_BCLK_PORT                           
#define I2S_BCLK_PORT                            SL_GPIO_PORT_A
#endif
#ifndef I2S_BCLK_PIN                            
#define I2S_BCLK_PIN                             6
#endif

#ifndef I2S_LRCLK_PORT                          
#define I2S_LRCLK_PORT                           SL_GPIO_PORT_A
#endif
#ifndef I2S_LRCLK_PIN                           
#define I2S_LRCLK_PIN                            7
#endif



#ifndef RX_COMPLETE_PORT                        
#define RX_COMPLETE_PORT                         SL_GPIO_PORT_A
#endif
#ifndef RX_COMPLETE_PIN                         
#define RX_COMPLETE_PIN                          10
#endif

#ifndef ENABLE_VCOM_PORT                        
#define ENABLE_VCOM_PORT                         SL_GPIO_PORT_A
#endif
#ifndef ENABLE_VCOM_PIN                         
#define ENABLE_VCOM_PIN                          11
#endif



#ifndef CODEC_SCL_PORT                          
#define CODEC_SCL_PORT                           SL_GPIO_PORT_B
#endif
#ifndef CODEC_SCL_PIN                           
#define CODEC_SCL_PIN                            2
#endif

#ifndef CODEC_SDA_PORT                          
#define CODEC_SDA_PORT                           SL_GPIO_PORT_B
#endif
#ifndef CODEC_SDA_PIN                           
#define CODEC_SDA_PIN                            3
#endif

#ifndef RX_PREDET_PORT                          
#define RX_PREDET_PORT                           SL_GPIO_PORT_B
#endif
#ifndef RX_PREDET_PIN                           
#define RX_PREDET_PIN                            4
#endif

#ifndef ENABLE_DISPLAY_PORT                     
#define ENABLE_DISPLAY_PORT                      SL_GPIO_PORT_B
#endif
#ifndef ENABLE_DISPLAY_PIN                      
#define ENABLE_DISPLAY_PIN                       5
#endif

#ifndef I2S_SDI_PORT                            
#define I2S_SDI_PORT                             SL_GPIO_PORT_C
#endif
#ifndef I2S_SDI_PIN                             
#define I2S_SDI_PIN                              0
#endif

#ifndef I2S_SDO_PORT                            
#define I2S_SDO_PORT                             SL_GPIO_PORT_C
#endif
#ifndef I2S_SDO_PIN                             
#define I2S_SDO_PIN                              1
#endif

#ifndef SPI2S_GUARD_PORT                        
#define SPI2S_GUARD_PORT                         SL_GPIO_PORT_C
#endif
#ifndef SPI2S_GUARD_PIN                         
#define SPI2S_GUARD_PIN                          2
#endif


#ifndef TX_COMPLETE_PORT                        
#define TX_COMPLETE_PORT                         SL_GPIO_PORT_C
#endif
#ifndef TX_COMPLETE_PIN                         
#define TX_COMPLETE_PIN                          4
#endif

#ifndef RX_ACTIVE_PORT                          
#define RX_ACTIVE_PORT                           SL_GPIO_PORT_C
#endif
#ifndef RX_ACTIVE_PIN                           
#define RX_ACTIVE_PIN                            5
#endif

#ifndef LED0_PORT                               
#define LED0_PORT                                SL_GPIO_PORT_C
#endif
#ifndef LED0_PIN                                
#define LED0_PIN                                 6
#endif

#ifndef LED1_PORT                               
#define LED1_PORT                                SL_GPIO_PORT_C
#endif
#ifndef LED1_PIN                                
#define LED1_PIN                                 7
#endif

#ifndef TX_ACTIVE_PORT                          
#define TX_ACTIVE_PORT                           SL_GPIO_PORT_C
#endif
#ifndef TX_ACTIVE_PIN                           
#define TX_ACTIVE_PIN                            8
#endif





#ifndef TX_SYNCSENT_PORT                        
#define TX_SYNCSENT_PORT                         SL_GPIO_PORT_D
#endif
#ifndef TX_SYNCSENT_PIN                         
#define TX_SYNCSENT_PIN                          3
#endif

#ifndef RX_FRAMEDET_PORT                        
#define RX_FRAMEDET_PORT                         SL_GPIO_PORT_D
#endif
#ifndef RX_FRAMEDET_PIN                         
#define RX_FRAMEDET_PIN                          4
#endif




// [CUSTOM_PIN_NAME]$


#endif // PIN_CONFIG_H


