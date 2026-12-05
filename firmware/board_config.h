#ifndef DA_BOARD_CONFIG_H
#define DA_BOARD_CONFIG_H

/* Safety gate: set to 1 ONLY after verifying actual BRD4180B+BRD4001A EXP
 * header wiring, 3.3 V power/logic, and Simplicity Studio Pin Tool.
 * Reserved pins on BRD4180B:
 *   USART0 (VCOM UART): PA05 (TX), PA06 (RX)
 *   USART2 (Memory LCD): PC00 (MOSI), PC02 (CLK), PC03 (CS), PA00 (EXTCOMIN)
 *   I2C0   (HTU21D):     PB00 (SCL), PB01 (SDA) (verify in Pin Tool)
 *   USART1 (RC522 SPI):  Define free EXP pins below after checking UG427. */
#define DA_WIRING_VERIFIED 1

/* Variant 1=SHT21, 2=HTU21D (user module HTU21 04027 -> 2). */
#define DA_SHT_VARIANT 2

/* RC522 (USART2 SPI Mode 0, shared with MemLCD bus on EXP header, own CS/RST):
 *   - MOSI = PC00 (EXP4)
 *   - MISO = PC01 (EXP6)
 *   - SCK  = PC02 (EXP8)
 *   - CS   = PD02 (EXP11, active LOW; MemLCD uses PC03/EXP10 active HIGH)
 *   - RST  = PD03 (EXP13) */
#define DA_RC522_MOSI_PORT gpioPortC
#define DA_RC522_MOSI_PIN  0u
#define DA_RC522_MISO_PORT gpioPortC
#define DA_RC522_MISO_PIN  1u
#define DA_RC522_SCK_PORT  gpioPortC
#define DA_RC522_SCK_PIN   2u
#define DA_RC522_CS_PORT   gpioPortD
#define DA_RC522_CS_PIN    2u
#define DA_RC522_RST_PORT  gpioPortD
#define DA_RC522_RST_PIN   3u

#if DA_WIRING_VERIFIED
#if DA_SHT_VARIANT != 1 && DA_SHT_VARIANT != 2
#error Select DA_SHT_VARIANT (1=SHT21, 2=HTU21D)
#endif
#if !defined(DA_RC522_MOSI_PORT) || !defined(DA_RC522_MOSI_PIN) ||             \
    !defined(DA_RC522_MISO_PORT) || !defined(DA_RC522_MISO_PIN) ||             \
    !defined(DA_RC522_SCK_PORT) || !defined(DA_RC522_SCK_PIN) ||               \
    !defined(DA_RC522_CS_PORT) || !defined(DA_RC522_CS_PIN) ||                 \
    !defined(DA_RC522_RST_PORT) || !defined(DA_RC522_RST_PIN)
#error Define all DA_RC522_* SPI/CS/RST ports and pins from confirmed schematic
#endif
#endif

#endif /* DA_BOARD_CONFIG_H */
