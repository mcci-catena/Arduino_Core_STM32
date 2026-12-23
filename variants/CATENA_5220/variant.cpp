/*
  Copyright (c) 2011 Arduino.  All right reserved.
  Copyright (c) 2026 MCCI Corporation.  All rights reserved.

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
  See the GNU Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 */

#include "variant.h"
#include "stm32l0xx_ll_rcc.h"
#include "Arduino.h" // for Serial4/HAVE_HWSERIAL4, needed by initVariant() below

#ifdef __cplusplus
extern "C" {
#endif

// Pin number
// This array allows to map Arduino pin number(Dx or x)
// to STM32 PinName (PX_n) -- don't forget to also change variant.h
const PinName digitalPin[] = {
//PX_n,  //Dx
  PA_10, //D0      D0_RX
  PA_9,  //D1      D1_TX
  PB_15, //D2      RADIO_MOSI   Murata internal
  PB_14, //D3      RADIO_MISO   Murata internal
  PB_13, //D4      RADIO_SCK    Murata internal
  PB_6,  //D5      D5
  PA_13, //D6      D6_SWDIO
  PB_12, //D7      RADIO_NSS    Murata internal
  PB_1,  //D8      RADIO_RESET  Murata internal
  PA_14, //D9      D9_SWCLK
  PA_7,  //D10     D10
  PA_6,  //D11     D11
  PB_7,  //D12     D12
  PB_2,  //D13     D13_LED
  PA_4,  //D14/A0  A0
  PA_3,  //D15/A1  A1
  PA_2,  //D16/A2  A2
  PA_0,  //D17/A3  A3
  PA_1,  //D18/A4  A4
  PA_8,  //D19     NSS
  PB_9,  //D20     SDA
  PB_8,  //D21     SCL
  PB_4,  //D22     MISO
  PB_5,  //D23     MOSI
  PB_3,  //D24     SCK
  PB_0,  //D25     RADIO_DIO_1   (main IRQ)
  PA_15, //D26     RADIO_ANT_SWITCH_RX   (CRF1, TX/RX control)
  PA_5,  //D27     ACC_INT_1
  PB_11, //D28     I2C2_SDA
  PB_10, //D29     I2C2_SCL
  PC_2,  //D30     RADIO_BUSY Murata internal
  PA_11, //D31     PA11_EN, external I2C Level shifter enable
  PA_12, //D32     PA12, D12
};

#ifdef __cplusplus
}
#endif

// This board's RS485 transceiver is wired to PA_0/PA_1 backwards relative
// to the STM32L072's USART4 AF6 assignment. Declare the swap so uart_init()
// enables the chip's internal TX/RX swap feature; Serial4's pins are left
// at their normal (unswapped) default -- see the comment in
// PeripheralPins.c for why that's correct.
void initVariant(void)
{
#if defined(HAVE_HWSERIAL4)
    Serial4.setSwapTxRx(true);
#endif

    // ------------------------------------------------------------------
    // Analog pins: PA4 (A0), PA3 (A1) and PA2 (A2).
    //
    // A pin that is left as a floating digital input can leak current
    // through its input buffer while the MCU sleeps. These pins are set to
    // analog mode here, once, so that every sketch on this board gets the
    // low sleep current.
    //
    // PA4 (A0, net A0_VIN_MON) is the Vbat (VIN) sense input.
    //
    // On Rev A the supply is measured with a resistor divider: R2 (200
    // kohm) from +VIN and R1 (100 kohm) to ground, always connected. The
    // midpoint goes through the solder jumper SJ3 to PA4 (ADC_IN4), which
    // Catena5220::ReadVbat() reads.
    //
    // The STM32L0 resets PA4 to a floating digital input (GPIOA->MODER
    // reads 0xEBFFFCFF after reset), and neither the bootloader, this core,
    // nor the libraries change it. With the divider midpoint on a digital
    // input, the input buffer leaks current in sleep. Measured on a
    // Catena 5220 Rev A: about 74 uA average sleep current with PA4 left as
    // a digital input, about 15 to 16 uA with PA4 in analog mode. About 11
    // to 12 uA of the remainder is the divider itself (3.7 V / 300 kohm).
    //
    // Analog mode costs nothing: the ADC only needs the pin in analog mode,
    // and analogRead() and ReadVbat() work unchanged. A sketch that wants
    // one of these pins as a digital pin can still call pinMode().
    //
    // PA3 (A1) and PA2 (A2): the STM32L0 reset value of GPIOA->MODER is
    // 0xEBFFFCFF, so these two pins already reset to analog mode, and
    // neither the bootloader, this core, nor the libraries change them.
    // They are set again here as a safeguard, so that a later change in
    // any of those cannot leave them floating (see mcci-catena/bootloader
    // issue 46). Measured on a Catena 5220 Rev A with a USB serial adapter
    // connected: 18.4 uA average sleep current with PA4 only, 18.5 uA with
    // PA2, PA3 and PA4. There is no measurable difference.
    //
    // Not handled here: Rev B puts a switch in front of the divider,
    // controlled by PA12 (net PA12_SEL), to stop the divider current. On
    // Rev A, PA12 goes only to a test point (TP13), so there is nothing to
    // control. Add the Rev B support when Rev B is in production.
    // ------------------------------------------------------------------
    GPIO_InitTypeDef gpio = {};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    // PA4 (A0), PA3 (A1) and PA2 (A2): see the comment above.
    gpio.Pin = GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);
}

// ----------------------------------------------------------------------------
