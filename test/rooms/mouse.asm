; mouse.asm: a harmless little disk: a picture of 320 by 200, and the mouse (through the BIOS, call 15 c2) draws a line in it. For test/rooms/pictures.sh.
org 0x7c00
bits 16
    cli
    xor ax, ax
    mov ds, ax
    mov ss, ax
    mov sp, 0x7c00
    sti
    mov ax, 0x13
    int 0x10
    mov ax, 0xc205
    mov bh, 3
    int 0x15
    jc bad
    xor ax, ax
    mov es, ax
    mov ax, 0xc207
    mov bx, came
    int 0x15
    jc bad
    mov ax, 0xc200
    mov bh, 1
    int 0x15
    jc bad
w:  hlt
    jmp w
bad: mov ax, 0xa000
    mov es, ax
    xor di, di
    mov al, 4
    mov cx, 64000
    rep stosb
    jmp w
came: push bp                       ; far return 4, then: 0, y, x, buttons
    mov bp, sp
    pusha
    push es
    mov ax, 0xa000
    mov es, ax
    mov dx, [bp + 10]               ; x
    mov bx, [bp + 12]               ; buttons and directions
    test bl, 16
    jz a
    or dh, 0xff
a:  mov cx, [bp + 8]
    test bl, 32
    jz b
    or ch, 0xff
b:  add [cs:x], dx
    sub [cs:y], cx
    imul di, [cs:y], 320
    add di, [cs:x]
    mov ax, 0x0a0a
    test bl, 1
    jz c
    mov ax, 0x0c0c
c:  stosw
    add di, 318
    stosw
    pop es
    popa
    pop bp
    retf
x: dw 100
y: dw 50
    times 510 - ($ - $$) db 0
    dw 0xaa55
    times 65536 - 512 db 0
