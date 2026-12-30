// ARM7 I/O registers used by the SPI and backup code.
#ifndef SPI_REGS_ARM7_H
#define SPI_REGS_ARM7_H

#include "include/nds/types.h"

#define REG_SPICNT      (*(volatile u16 *)0x040001c0)
#define REG_SPIDATA     (*(volatile u16 *)0x040001c2)
#define REG_EXTKEYIN    (*(volatile u16 *)0x04000136)
#define REG_RTC         (*(volatile u16 *)0x04000138)
#define REG_POWCNT2     (*(volatile u16 *)0x04000304)

#endif // SPI_REGS_ARM7_H
