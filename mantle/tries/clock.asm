; clock.asm: the first sector of a pretend disk: does the clock chip do what a system expects, and do the processor's well-known numbers answer? mantle/tries.c looks at what it wrote down.
; nasm -f bin clock.asm -o c; the bytes are in mantle/tries.c (try_clock_).
; 5f1: how far it got. 600, 602, 604: beats, seconds, alarms. 610: beats in 18 ticks of the metronome at 1024 a second; 612: at 8192. 614, 616: seconds and alarms in 73 ticks.
; 620 ... : the time after new year. 628, 629: a byte of its own, a byte it may not change. 62a: well-known numbers that didn't answer. 62c: numbers that don't exist, and really didn't answer (2)
bits 16
org 0x7c00
%macro put 2
    mov ax, %1 | %2 << 8
    call put_
%endmacro
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov di, 0x600
    mov cx, 32
    rep stosw
    mov word [0x1c0], called        ; line 8
    mov [0x1c2], ax
    mov word [0x34], wrong          ; "you may not"
    mov [0x36], ax
    mov al, 0xfe
    out 0xa1, al
    put 10, 0x26                    ; 1024 beats a second
    put 11, 0x42
    mov cx, 18
    call wait_
    mov [0x610], bx
    put 10, 0x23                    ; 8192
    mov cx, 18
    call wait_
    mov [0x612], bx
    inc byte [0x5f1]
    put 11, 0x82                    ; stand still: it's 31 December 2031, 23:59:58, and the alarm is at any minute, second 1
    mov si, year_end
.next:
    lodsw
    cmp al, 0xff
    je .set
    call put_
    jmp .next
.set:
    put 11, 0x32
    mov word [0x602], 0
    mov cx, 73
    call wait_
    put 11, 2
    mov ax, [0x602]
    mov [0x614], ax
    mov ax, [0x604]
    mov [0x616], ax
    inc byte [0x5f1]
    mov si, reads
    mov di, 0x620
    mov cx, 9
.read:
    lodsb
    out 0x70, al
    in al, 0x71
    stosb
    loop .read
    inc byte [0x5f1]
    mov si, numbers
.number:
    xor ecx, ecx
    mov cx, [si]
    inc si
    inc si
    jcxz .strange
    rdmsr
    jmp .number
.strange:
    mov cx, 0x199
    wrmsr
    mov cx, 0x1fc
    wrmsr
    mov ax, [0x606]
    mov [0x62a], ax
    mov word [0x606], 0
    mov ecx, 0x40000000
    rdmsr
    mov ecx, 0x12345
    rdmsr
    mov ax, [0x606]
    mov [0x62c], ax
    inc byte [0x5f1]
stop:
    cli
    hlt
    jmp stop
put_:                               ; al: which byte, ah: what
    out 0x70, al
    mov al, ah
    out 0x71, al
    ret
wait_:                              ; cx ticks of the metronome. bx: beats meanwhile
    mov al, 12
    out 0x70, al
    in al, 0x71
    mov dx, [0x46c]
    sti
.edge:
    hlt
    cmp dx, [0x46c]
    je .edge
    mov word [0x600], 0
    add cx, [0x46c]
.on:
    hlt
    cmp [0x46c], cx
    js .on
    cli
    mov bx, [0x600]
    ret
called:
    push ax
    mov al, 12
    out 0x70, al
    in al, 0x71
    test al, 0x40
    jz .a
    inc word [0x600]
.a: test al, 0x10
    jz .b
    inc word [0x602]
.b: test al, 0x20
    jz .c
    inc word [0x604]
.c: mov al, 0x20
    out 0xa0, al
    out 0x20, al
    pop ax
    iret
wrong:                              ; count it, and go behind the order
    push bp
    mov bp, sp
    add word [bp + 2], 2
    inc word [0x606]
    pop bp
    iret
year_end: db 0, 0x58, 2, 0x59, 4, 0x23, 7, 0x31, 8, 0x12, 9, 0x31, 50, 0x20, 1, 1, 3, 0xff, 5, 0xff, 0x40, 0xa7, 0x17, 0x5a, 0xff, 0
reads: db 0, 2, 4, 7, 8, 9, 50, 6, 0x40
numbers: dw 0x17, 0x1b, 0x34, 0x35, 0x3a, 0x8b, 0xc1, 0xcd, 0xce, 0xe2, 0xfe, 0x11e, 0x140, 0x179, 0x186, 0x198, 0x199, 0x19a, 0x19c, 0x1a0, 0x1a2, 0x1a4, 0x1aa, 0x1ad, 0x1c9, 0x1d9, 0x1db, 0x1fc, 0x277, 0x2ff, 0x400, 0x606, 0x611, 0
    times 510 - ($ - $$) db 0
    dw 0xaa55
