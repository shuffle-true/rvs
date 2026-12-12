; ATmega8/ATmega8A, external 16 MHz clock, USART 250000 baud 8N1.
; Intervals are CPU cycles. Admission rule: P % 4 == 0, P >= 2560 * length.
.equ TIMER1_INTERVAL = 32000
.equ TIMER2_INTERVAL = 48000
.equ F_CPU = 16000000
.equ UBRR_VALUE = 3
.equ MAX_STRING = 16
.equ RAMEND = 0x045f
.equ SREG = 0x3f
.equ SPH = 0x3e
.equ SPL = 0x3d
.equ TIMSK = 0x39
.equ TIFR = 0x38
.equ TCCR1A = 0x2f
.equ TCCR1B = 0x2e
.equ TCNT1H = 0x2d
.equ TCNT1L = 0x2c
.equ OCR1AH = 0x2b
.equ OCR1AL = 0x2a
.equ OCR1BH = 0x29
.equ OCR1BL = 0x28
.equ UCSRC = 0x20
.equ UBRRH = 0x20
.equ DDRB = 0x17
.equ UDR = 0x0c
.equ UCSRA = 0x0b
.equ UCSRB = 0x0a
.equ UBRRL = 0x09
; SRAM layout. Both config banks for each timer fit in one 256-byte page.
; A bank: period low, period high, byte length, 16 bytes of text.
.equ ACTIVE1 = 0x60
.equ ACTIVE2 = 0x61
.equ PENDING1 = 0x62
.equ PENDING2 = 0x63
.equ TX_HEAD = 0x64
.equ TX_TAIL = 0x65
.equ RX_HEAD = 0x66
.equ RX_TAIL = 0x67
.equ RX_FAULT = 0x68
.equ TX_FAULT = 0x69
.equ CMD_LEN = 0x6a
.equ CMD_DROP = 0x6b
.equ CONFIG1 = 0x100
.equ CONFIG2 = 0x140
.equ TX_BUF = 0x200
.equ RX_BUF = 0x300
.equ CMD_BUF = 0x340
