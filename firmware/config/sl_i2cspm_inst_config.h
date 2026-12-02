#ifndef SL_I2CSPM_INST_CONFIG_H
#define SL_I2CSPM_INST_CONFIG_H

/* Standard 100 kHz I2C0 configuration template for BRD4180B + HTU21D/SHT21.
 * Verify SCL/SDA pin assignment in Simplicity Studio Pin Tool before wiring. */
#define SL_I2CSPM_INST_REFERENCE_CLOCK 0
#define SL_I2CSPM_INST_SPEED_MODE      0

#ifndef SL_I2CSPM_INST_PERIPHERAL
#define SL_I2CSPM_INST_PERIPHERAL      I2C0
#endif
#ifndef SL_I2CSPM_INST_PERIPHERAL_NO
#define SL_I2CSPM_INST_PERIPHERAL_NO   0
#endif

#ifndef SL_I2CSPM_INST_SCL_PORT
#define SL_I2CSPM_INST_SCL_PORT        gpioPortB
#endif
#ifndef SL_I2CSPM_INST_SCL_PIN
#define SL_I2CSPM_INST_SCL_PIN         0
#endif

#ifndef SL_I2CSPM_INST_SDA_PORT
#define SL_I2CSPM_INST_SDA_PORT        gpioPortB
#endif
#ifndef SL_I2CSPM_INST_SDA_PIN
#define SL_I2CSPM_INST_SDA_PIN         1
#endif

#endif /* SL_I2CSPM_INST_CONFIG_H */
