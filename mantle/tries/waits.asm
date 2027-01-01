; waits.asm: the first sector of a pretend disk: does a room get stuck with the BIOS's clock? mantle/tries.c says what it means. nasm -f bin waits.asm -o w; the bytes are in mantle/tries.c.
; 5f0: which one. 5f1: how far it got.
bits 16
org 0x7c00
    cmp byte [0x5f0], 1
    je count
    mov al, 0xff                    ; all lines covered: no beat, no key, nothing
    out 0x21, al
    out 0xa1, al
    mov ah, 0x86                    ; "wait a tenth of a second"
    mov cx, 1
    mov dx, 0x86a0
    int 0x15
    mov byte [0x5f1], 1
stop:
    cli
    hlt
    jmp stop
count:                              ; write strange numbers into the processor's count of ticks. After each, the clock must go on: three beats
    mov si, numbers
.next:
    mov ecx, 0x10
    mov eax, [si]
    mov edx, [si + 4]
    wrmsr
    mov bx, [0x46c]
    add bx, 3
.beat:
    sti
    hlt
    cmp [0x46c], bx
    js .beat
    inc byte [0x5f1]
    add si, 8
    cmp si, numbers + 32
    jb .next
    jmp stop
numbers: dq 0, 0x4000000000000000, 0xfffffffffffff000, 5
    times 510 - ($ - $$) db 0
    dw 0xaa55
