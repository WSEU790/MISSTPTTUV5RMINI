#!/usr/bin/env python3
r"""Build and run tests/bk4829_host.c (the RF chip's driver and the radio core, with the chip's bus decoded) for both
kinds of radio.

    python tests/bk4829_host.py

Needs a host gcc (MSYS2 mingw64 on Windows: put C:\msys64\mingw64\bin on PATH).
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GPIO = '''#define DRIVER_GPIO_H
#include <stdbool.h>
#include <stdint.h>
void GPIO_SetBit(uint8_t pin);
void GPIO_ClearBit(uint8_t pin);
bool GPIO_CheckBit(uint8_t pin);
void GPIO_Write(uint8_t pin, bool on);
void GPIO_ConfigOutput(uint8_t pin, bool initial);
void GPIO_ConfigInput(uint8_t pin, bool pull_up);
void GPIO_SetPullUp(uint8_t pin, bool on);
void GPIO_SetInput(uint8_t pin);
void GPIO_SetOutput(uint8_t pin);
#define P33_Read  p33_read_hw
#define P33_Write p33_write_hw
#include "bsp/ac695n.h"
#undef P33_Read
#undef P33_Write
uint8_t P33_Read(uint16_t reg);
void P33_Write(uint16_t reg, uint8_t val);
'''
SRC = ['driver/bk4819.c', 'driver/io.c', 'radio/radio.c', 'radio/txlock.c', 'radio/tones.c', 'radio/ax25.c', 'store/calib.c']


def main():
    out = os.path.join(ROOT, 'build', 'host')
    os.makedirs(out, exist_ok=True)
    pins = os.path.join(out, 'bk4829_gpio.h')      # in place of driver/gpio.h, which is the MCU's registers
    with open(pins, 'w') as f:
        f.write(GPIO)
    rc = 0
    for kind in ('nrf', 'nrfb'):
        exe = os.path.join(out, 'bk4829_host_%s%s' % (kind, '.exe' if os.name == 'nt' else ''))
        subprocess.run(['gcc', '-std=c11', '-O1', '-Wall', '-Wextra', '-Werror', '-DRADIO_ENABLE_TX=1', '-I', os.path.join(ROOT, 'src'), '-include', pins,
                        os.path.join(ROOT, 'tests', 'bk4829_host.c')]
                       + [os.path.join(ROOT, 'src', *s.split('/')) for s in SRC]
                       + [os.path.join(ROOT, 'src', 'variant', kind + '.c'), '-o', exe], check=True)
        rc |= subprocess.run([exe]).returncode
    return rc


if __name__ == '__main__':
    sys.exit(main())
