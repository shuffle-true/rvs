; AVR Assembler (AVRA / Microchip AVRASM2), no Arduino runtime or C code.
; Timer1 normal mode, clock /1. A and B implement independent logical timers.
; OCR_next = OCR_previous + period, so interrupt latency does not accumulate.
; PB1/OC1A and PB2/OC1B toggle in hardware exactly at each compare match.
; All ISR scratch registers and SREG are saved; ISR nesting is disabled.
; r1 is permanently zero. Main owns r16-r25, X, Y, Z outside ISRs.
.cseg
.org 0
    rjmp reset
    rjmp unexpected
    rjmp unexpected
    rjmp unexpected
    rjmp unexpected
    rjmp unexpected
    rjmp timer1_isr
    rjmp timer2_isr
    rjmp unexpected
    rjmp unexpected
    rjmp unexpected
    rjmp rx_isr
    rjmp tx_isr
    rjmp unexpected
    rjmp unexpected
    rjmp unexpected
    rjmp unexpected
    rjmp unexpected
    rjmp unexpected

reset:
    cli
    clr r1
    ldi r16, high(RAMEND)
    out SPH, r16
    ldi r16, low(RAMEND)
    out SPL, r16
    ldi r26, 0x60
    ldi r27, 0
    ldi r18, 12
clear_state:
    st X+, r1
    dec r18
    brne clear_state
    ldi r16, 0x40
    sts ACTIVE2, r16
    ldi r30, low(default1*2)
    ldi r31, high(default1*2)
    ldi r26, low(CONFIG1)
    ldi r27, high(CONFIG1)
    rcall init_config
    ldi r30, low(default2*2)
    ldi r31, high(default2*2)
    ldi r26, low(CONFIG2)
    ldi r27, high(CONFIG2)
    rcall init_config
    ; Fail visibly if compile-time periods violate the same admission policy.
    ldi r26, low(CONFIG1)
    ldi r27, high(CONFIG1)
    rcall validate
    tst r16
    breq boot_invalid
    ldi r26, low(CONFIG2)
    ldi r27, high(CONFIG2)
    rcall validate
    tst r16
    breq boot_invalid
    out UBRRH, r1
    ldi r16, UBRR_VALUE
    out UBRRL, r16
    out UCSRA, r1
    ldi r16, 0x86
    out UCSRC, r16
.if LEVEL == 3
    ldi r16, 0x98
.else
    ldi r16, 0x08
.endif
    out UCSRB, r16
    ldi r16, 0x06
    out DDRB, r16
    ldi r16, 0x50
    out TCCR1A, r16
    out TCCR1B, r1
    out TCNT1H, r1
    out TCNT1L, r1
    ldi r16, high(TIMER1_INTERVAL)
    out OCR1AH, r16
    ldi r16, low(TIMER1_INTERVAL)
    out OCR1AL, r16
    ldi r16, high(TIMER2_INTERVAL)
    out OCR1BH, r16
    ldi r16, low(TIMER2_INTERVAL)
    out OCR1BL, r16
    ldi r16, 0x18
    out TIFR, r16
    out TIMSK, r16
    ldi r16, 1
    out TCCR1B, r16
    sei
main:
.if LEVEL == 3
    rcall receive_step
    ; Report a rejected whole frame if a nonconforming host floods commands.
    lds r16, TX_FAULT
    tst r16
    breq main_no_fault
    ; Consume the flag atomically so a later overflow is not overwritten.
    in r25, SREG
    cli
    lds r16, TX_FAULT
    sts TX_FAULT, r1
    out SREG, r25
    ldi r30, low(msg_tx*2)
    ldi r31, high(msg_tx*2)
    rcall reply
main_no_fault:
.endif
    rjmp main
boot_invalid:
    ; No timers run with invalid build-time constants; PB0 stays high.
    sbi DDRB, 0
    sbi 0x18, 0
    rjmp boot_invalid
unexpected:
    reti

init_config:
    ldi r18, 19
init_config_loop:
    lpm r16, Z+
    st X+, r16
    dec r18
    brne init_config_loop
    ret

; Validate X -> candidate. Result r16=1/0. Clobbers r17-r20 and X.
; P is a 16-bit count of CPU cycles, multiple of 4. 2 <= L <= 16.
; P >= 2560*L gives each timer <= 25% of 250000 baud 8N1 wire capacity.
validate:
    ld r17, X+
    ld r18, X+
    ld r19, X
    mov r20, r17
    andi r20, 3
    brne validation_bad
    cpi r19, 2
    brlo validation_bad
    cpi r19, 17
    brsh validation_bad
    mov r20, r19
    lsl r20
    lsl r19
    lsl r19
    lsl r19
    add r20, r19
    cp r18, r20
    brlo validation_bad
    ldi r16, 1
    ret
validation_bad:
    clr r16
    ret

timer1_isr:
    push r16
    in r16, SREG
    push r16
    push r17
    push r18
    push r19
    push r26
    push r27
    push r30
    push r31
    lds r26, ACTIVE1
    lds r16, PENDING1
    tst r16
    breq timer1_active
    ldi r16, 0x20
    eor r26, r16
    sts ACTIVE1, r26
    sts PENDING1, r1
timer1_active:
    ldi r27, 1
    ld r17, X+
    ld r18, X+
    in r16, OCR1AL
    in r19, OCR1AH
    add r16, r17
    adc r19, r18
    out OCR1AH, r19
    out OCR1AL, r16
    rcall enqueue_timer
    rjmp timer_restore
timer2_isr:
    push r16
    in r16, SREG
    push r16
    push r17
    push r18
    push r19
    push r26
    push r27
    push r30
    push r31
    lds r26, ACTIVE2
    lds r16, PENDING2
    tst r16
    breq timer2_active
    ldi r16, 0x20
    eor r26, r16
    sts ACTIVE2, r26
    sts PENDING2, r1
timer2_active:
    ldi r27, 1
    ld r17, X+
    ld r18, X+
    in r16, OCR1BL
    in r19, OCR1BH
    add r16, r17
    adc r19, r18
    out OCR1BH, r19
    out OCR1BL, r16
    rcall enqueue_timer
timer_restore:
    pop r31
    pop r30
    pop r27
    pop r26
    pop r19
    pop r18
    pop r17
    pop r16
    out SREG, r16
    pop r16
    reti

; Called only inside timer ISR. Copies an entire frame, never a partial frame.
enqueue_timer:
    ld r18, X+
    lds r30, TX_HEAD
    lds r16, TX_TAIL
    sub r16, r30
    dec r16
    cp r16, r18
    brlo queue_full
    ldi r31, 2
enqueue_timer_loop:
    ld r17, X+
    st Z, r17
    inc r30
    dec r18
    brne enqueue_timer_loop
    sts TX_HEAD, r30
    sbi UCSRB, 5
    ret
queue_full:
    ldi r16, 1
    sts TX_FAULT, r16
    ret

tx_isr:
    push r16
    in r16, SREG
    push r16
    push r17
    push r30
    push r31
    lds r30, TX_TAIL
    lds r16, TX_HEAD
    cp r30, r16
    breq tx_empty
    ldi r31, 2
    ld r17, Z
    out UDR, r17
    inc r30
    sts TX_TAIL, r30
    cp r30, r16
    brne tx_done
tx_empty:
    cbi UCSRB, 5
tx_done:
    pop r31
    pop r30
    pop r17
    pop r16
    out SREG, r16
    pop r16
    reti

rx_isr:
.if LEVEL == 3
    push r16
    in r16, SREG
    push r16
    push r17
    push r18
    push r30
    push r31
    in r16, UCSRA
    in r17, UDR
    andi r16, 0x1c
    brne rx_bad
    lds r30, RX_HEAD
    mov r18, r30
    inc r18
    andi r18, 0x3f
    lds r16, RX_TAIL
    cp r18, r16
    breq rx_bad
    ldi r31, 3
    st Z, r17
    sts RX_HEAD, r18
    rjmp rx_done
rx_bad:
    ldi r16, 1
    sts RX_FAULT, r16
rx_done:
    pop r31
    pop r30
    pop r18
    pop r17
    pop r16
    out SREG, r16
    pop r16
.endif
    reti

.if LEVEL == 3
; The parser and validator run in foreground with interrupts enabled.
; Protocol: T1 HHHH / T2 HHHH (four hex digits, CPU cycles), S1 text,
; S2 text, R. LF terminates a command; CR is ignored. Printable ASCII only.
receive_step:
    lds r16, RX_FAULT
    tst r16
    breq receive_normal
    ; Discard potentially corrupted pending bytes and resynchronize at a future LF.
    in r25, SREG
    cli
    lds r16, RX_HEAD
    sts RX_TAIL, r16
    sts RX_FAULT, r1
    out SREG, r25
    ldi r16, 1
    sts CMD_DROP, r16
    sts CMD_LEN, r1
receive_normal:
    lds r30, RX_TAIL
    lds r16, RX_HEAD
    cp r30, r16
    brne receive_byte
    ret
receive_byte:
    ldi r31, 3
    ld r16, Z
    inc r30
    andi r30, 0x3f
    sts RX_TAIL, r30
    cpi r16, 13
    breq receive_return
    cpi r16, 10
    breq receive_line
    lds r17, CMD_DROP
    tst r17
    brne receive_return
    cpi r16, 32
    brlo receive_drop
    cpi r16, 127
    brsh receive_drop
    lds r18, CMD_LEN
    cpi r18, 31
    brsh receive_drop
    ldi r30, low(CMD_BUF)
    ldi r31, high(CMD_BUF)
    add r30, r18
    st Z, r16
    inc r18
    sts CMD_LEN, r18
receive_return:
    ret
receive_drop:
    ldi r17, 1
    sts CMD_DROP, r17
    ret
receive_line:
    lds r17, CMD_DROP
    tst r17
    breq receive_good_line
    sts CMD_DROP, r1
    sts CMD_LEN, r1
    ldi r30, low(msg_rx*2)
    ldi r31, high(msg_rx*2)
    rjmp reply
receive_good_line:
    lds r18, CMD_LEN
    sts CMD_LEN, r1
    tst r18
    breq receive_return
    rjmp command

command:
    ldi r30, low(CMD_BUF)
    ldi r31, high(CMD_BUF)
    ld r20, Z+
    cpi r20, 82
    brne command_not_reset
    cpi r18, 1
    breq reset_command
    rjmp syntax_error
command_not_reset:
    cpi r18, 3
    brsh command_length_ok
    rjmp syntax_error
command_length_ok:
    cpi r20, 84
    breq command_type_ok
    cpi r20, 83
    breq command_type_ok
    rjmp syntax_error
command_type_ok:
    ld r21, Z+
    cpi r21, 49
    breq select_timer1
    cpi r21, 50
    breq select_timer2
    rjmp syntax_error
select_timer1:
    lds r16, PENDING1
    lds r26, ACTIVE1
    rjmp timer_selected
select_timer2:
    lds r16, PENDING2
    lds r26, ACTIVE2
timer_selected:
    tst r16
    breq bank_available
    rjmp busy_error
bank_available:
    ld r16, Z+
    cpi r16, 32
    breq command_space_ok
    rjmp syntax_error
command_space_ok:
    ; No pending update: the active bank cannot change while being copied.
    ; X reads active, Y writes inactive. r22 remembers candidate base.
    ldi r27, 1
    mov r28, r26
    ldi r29, 1
    ldi r16, 0x20
    eor r28, r16
    mov r22, r28
    ldi r17, 19
clone_bank:
    ld r16, X+
    st Y+, r16
    dec r17
    brne clone_bank
    mov r28, r22
    cpi r20, 84
    breq command_period
    rjmp command_string
reset_command:
    lds r16, PENDING1
    lds r17, PENDING2
    or r16, r17
    breq reset_available
    rjmp busy_error
reset_available:
    ; This is an explicitly requested restart. Timer clock itself is never stopped.
    ; CLI protects the ATmega8 shared 16-bit temporary register and both deadlines.
    lds r26, ACTIVE1
    ldi r27, 1
    ld r18, X+
    ld r19, X
    lds r26, ACTIVE2
    ld r20, X+
    ld r21, X
    in r25, SREG
    cli
    in r16, TCNT1L
    in r17, TCNT1H
    add r18, r16
    adc r19, r17
    add r20, r16
    adc r21, r17
    out OCR1AH, r19
    out OCR1AL, r18
    out OCR1BH, r21
    out OCR1BL, r20
    ldi r16, 0x18
    out TIFR, r16
    out SREG, r25
    rjmp command_ok
command_period:
    cpi r18, 7
    breq period_length_ok
    rjmp syntax_error
period_length_ok:
    clr r23
    clr r24
    ldi r17, 4
parse_hex_loop:
    ld r16, Z+
    rcall hex_nibble
    cpi r16, 0xff
    brne hex_valid
    rjmp syntax_error
hex_valid:
    lsl r23
    rol r24
    lsl r23
    rol r24
    lsl r23
    rol r24
    lsl r23
    rol r24
    or r23, r16
    dec r17
    brne parse_hex_loop
    st Y+, r23
    st Y, r24
    rjmp candidate_ready
command_string:
    ; 0..14 printable ASCII payload bytes, then CR LF, total 2..16 bytes.
    subi r18, 3
    cpi r18, 15
    brlo string_length_ok
    rjmp range_error
string_length_ok:
    adiw r28, 2
    mov r16, r18
    subi r16, 254
    st Y+, r16
    tst r18
    breq string_end
string_copy:
    ld r16, Z+
    st Y+, r16
    dec r18
    brne string_copy
string_end:
    ldi r16, 13
    st Y+, r16
    ldi r16, 10
    st Y, r16
candidate_ready:
    mov r26, r22
    ldi r27, 1
    rcall validate
    tst r16
    brne candidate_valid
    rjmp range_error
candidate_valid:
    ; Publish only after the entire candidate was built and checked.
    ; A one-byte flag store is atomic; ISR swaps banks at the next event.
    ldi r16, 1
    cpi r21, 49
    brne publish_timer2
    sts PENDING1, r16
    rjmp command_ok
publish_timer2:
    sts PENDING2, r16
command_ok:
    ldi r30, low(msg_ok*2)
    ldi r31, high(msg_ok*2)
    rjmp reply
syntax_error:
    ldi r30, low(msg_syntax*2)
    ldi r31, high(msg_syntax*2)
    rjmp reply
range_error:
    ldi r30, low(msg_range*2)
    ldi r31, high(msg_range*2)
    rjmp reply
busy_error:
    ldi r30, low(msg_busy*2)
    ldi r31, high(msg_busy*2)
    rjmp reply

hex_nibble:
    cpi r16, 48
    brlo hex_bad
    cpi r16, 58
    brlo hex_decimal
    ori r16, 0x20
    cpi r16, 97
    brlo hex_bad
    cpi r16, 103
    brsh hex_bad
    subi r16, 87
    ret
hex_decimal:
    subi r16, 48
    ret
hex_bad:
    ldi r16, 0xff
    ret

; Flash reply format: length byte, exactly length data bytes.
; Atomic whole-frame append avoids interleaving replies with timer strings.
; Bounded CLI block <= 160 cycles for the replies below, never used for validation.
reply:
    lpm r18, Z+
    in r25, SREG
    cli
    lds r26, TX_HEAD
    lds r16, TX_TAIL
    sub r16, r26
    dec r16
    cp r16, r18
    brlo reply_full
    ldi r27, 2
reply_loop:
    lpm r16, Z+
    st X, r16
    inc r26
    dec r18
    brne reply_loop
    sts TX_HEAD, r26
    sbi UCSRB, 5
    out SREG, r25
    ret
reply_full:
    ldi r16, 1
    sts TX_FAULT, r16
    out SREG, r25
    ret
msg_ok:
    .db 4, "OK", 13, 10, 0
msg_syntax:
    .db 12, "ERR SYNTAX", 13, 10, 0
msg_range:
    .db 11, "ERR RANGE", 13, 10
msg_busy:
    .db 10, "ERR BUSY", 13, 10, 0
msg_rx:
    .db 8, "ERR RX", 13, 10, 0
msg_tx:
    .db 8, "ERR TX", 13, 10, 0
.endif
; One bank is 19 bytes; the last zero pads the flash data to an even size.
; Change strings AND length when editing these constants; max 16 including CR LF.
default1:
    .db low(TIMER1_INTERVAL), high(TIMER1_INTERVAL), 6, "ping", 13, 10, 0,0,0,0,0,0,0,0,0,0,0
default2:
    .db low(TIMER2_INTERVAL), high(TIMER2_INTERVAL), 6, "pong", 13, 10, 0,0,0,0,0,0,0,0,0,0,0
