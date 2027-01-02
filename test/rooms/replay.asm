; replay.asm: a harmless little program that starts from a disk in a room and writes onto that disk what another program wrote before, sector by sector. For test/rooms/watch-real.py.
; On the disk lies a list: at "list" (a sector's number) "tabs" sectors full of targets, four bytes each, and behind them the "count" sectors that go there. It writes them all, says DONE, and rests.
org 0x7c00
bits 16
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7000
    sti
    mov [drive], dl
    mov eax, [list]
    mov [lba], eax
    mov cx, [tabs]
t:  mov ah, 0x42
    call io
    inc dword [lba]
    add word [buffer], 512
    loop t
    mov ebp, [lba]
    mov word [buffer], 0x7200
    mov di, 0x8000
    mov cx, [count]
n:  mov [lba], ebp
    mov ah, 0x42
    call io
    mov eax, [di]
    mov [lba], eax
    mov ax, 0x4300
    call io
    inc ebp
    add di, 4
    loop n
    mov si, done
p:  lodsb
    or al, al
    jz w
    mov ah, 0x0e
    mov bx, 7
    int 0x10
    jmp p
w:  hlt
    jmp w
io: pushad
    mov si, dap
    mov dl, [drive]
    int 0x13
    mov si, no
    jc p
    popad
    ret
done:  db "DONE", 0
no:    db "NO", 0
drive: db 0
    align 4, db 0
dap:   db 16, 0
       dw 1
buffer: dw 0x8000, 0
lba:   dd 0, 0
times 424-($-$$) db 0
list:  dd 0
tabs:  dw 0
count: dw 0
