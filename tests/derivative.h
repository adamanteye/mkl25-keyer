/* Host stand-ins for the CodeWarrior peripheral registers used by the keyer. */
#ifndef TEST_DERIVATIVE_H
#define TEST_DERIVATIVE_H

static volatile unsigned int GPIOA_PDDR, GPIOB_PDDR, GPIOC_PDDR, GPIOE_PDDR;
static volatile unsigned int GPIOB_PDOR, GPIOC_PDOR, GPIOE_PDOR;
static volatile unsigned int PORTA_ISFR, PORTA_PCR1, PORTA_PCR5, PORTA_PCR12, PORTA_PCR14;
static volatile unsigned int PORTB_PCR19, PORTC_PCR0, PORTC_PCR8, PORTC_PCR9, PORTC_PCR12, PORTC_PCR13, PORTE_PCR3;
static volatile unsigned int TPM0_CNT, TPM0_MOD, TPM0_SC, TPM0_C4SC, TPM0_C4V;
static volatile unsigned int ADC0_CFG1, ADC0_CFG2, ADC0_SC2, ADC0_SC3, ADC0_SC1A, ADC0_RA;
static volatile unsigned int NVIC_ISER, SYST_RVR, SYST_CVR, SYST_CSR;
static volatile unsigned int SIM_SCGC4, SIM_SCGC5, SIM_SCGC6, SIM_SOPT2;
static volatile unsigned int GPIOD_PDOR, GPIOD_PDDR, PORTE_PCR31, PORTD_PCR1, PORTD_PCR2, PORTD_PCR3;
static volatile unsigned char SPI0_C1, SPI0_BR, SPI0_S, SPI0_D;

#define SIM_SCGC5_PORTD_MASK     16u
#define SIM_SCGC4_SPI0_MASK      1u
#define PORT_PCR_MUX(x)          ((x) << 8)
#define ADC_SC1_COCO_MASK        0x80u
#define SIM_SOPT2_TPMSRC(x)      (x)
#define SIM_SOPT2_PLLFLLSEL_MASK 2u
#define SIM_SCGC5_PORTA_MASK     1u
#define SIM_SCGC5_PORTB_MASK     2u
#define SIM_SCGC5_PORTC_MASK     4u
#define SIM_SCGC5_PORTE_MASK     8u
#define SIM_SCGC6_TPM0_MASK      1u
#define SIM_SCGC6_ADC0_MASK      2u

#endif
