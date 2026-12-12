; High level: commands, validation, double-buffered configuration.
; See REPORT_RU.md for the unavoidable distinction between event and UART timing.
.device ATmega8
.equ LEVEL = 3
.include "config.inc"
.include "firmware.inc"
