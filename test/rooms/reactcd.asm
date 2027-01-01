; reactcd.asm: a harmless little CD for test/rooms/react.sh: reads one of its own sectors through the disk's chip the quick way (DMA), as ReactOS and Linux do, and asks the drive for a short answer the same way.
org 0x7c00
bits 16
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    cld
    mov ax, 0xb10c                  ; the chip may reach into the memory (part 7, piece 1, byte 4): said through the BIOS
    mov bx, 7*8+1
    mov cx, 5
    mov di, 4
    int 0x1a
    mov ax, 0xb109
    mov di, 4
    int 0x1a
    cmp cx, 5
    mov si, t_may
    call says
    mov si, p_read                  ; sector 16, in two pieces of memory: 1000 bytes and 1048
    call packet
    jne .r
    cmp dword [0x9001], 'CD00'
    jne .r
    cmp dword [0xa000 + 1048 - 4], 0x5a5a5a5a       ; (something came to the end too)
    je .no
    cmp ax, ax
    jmp .r
.no: cmp sp, 0
.r: mov si, t_read
    call says
    mov si, p_who                   ; "who are you?": 36 bytes
    call packet
    jne .w
    cmp byte [0x9000], 5
    jne .w
    cmp dword [0x9000 + 36], 0x5a5a5a5a             ; and nothing behind them
.w: mov si, t_who
    call says
    mov si, p_far                   ; a sector that isn't there: it must say so, and not stand still
    call packet
    mov si, t_far
    mov al, [stood]
    and al, 1
    cmp al, 1
    call says
    mov si, t_end
    call text
    jmp $
; packet: the twelve bytes at si, the quick way. Equal = it went well: the line was pulled (4), no mistake (2), and the drive says 50
packet: mov di, 0x9000
    mov eax, 0x5a5a5a5a
    mov cx, 1536
    rep stosd
    mov dx, 0xc00c
    mov eax, list
    out dx, eax
    mov dx, 0xc00a
    mov al, 6
    out dx, al
    mov dx, 0x376                   ; the line may be pulled (nobody listens: cli)
    mov al, 0
    out dx, al
    cli
    mov dx, 0x176
    mov al, 0xa0
    out dx, al
    mov dx, 0x171
    mov al, 1
    out dx, al
    mov dx, 0x177
    mov al, 0xa0
    out dx, al
    mov dx, 0x170
    mov cx, 6
    rep outsw
    mov dx, 0xc008
    mov al, 9
    out dx, al
    mov cx, 0
.w: mov dx, 0xc00a
    in al, dx
    test al, 4
    loopz .w
    mov ah, al
    mov dx, 0xc008
    mov al, 0
    out dx, al
    mov dx, 0x177
    in al, dx
    mov [stood], al
    and ah, 6
    cmp ax, 0x0450
    ret
says: mov al, '1'
    je .a
    mov al, '0'
.a: push ax
    call text
    pop ax
    call letter
    mov al, 13
    call letter
    mov al, 10
letter: mov ah, 14
    mov bx, 7
    int 0x10
    ret
text: lodsb
    test al, al
    jz .r
    call letter
    jmp text
.r: ret
align 4
list: dd 0x9000, 1000, 0xa000, 0x80000000 + 1048
p_read db 0x28, 0, 0, 0, 0, 16, 0, 0, 1, 0, 0, 0
p_who db 0x12, 0, 0, 0, 36, 0, 0, 0, 0, 0, 0, 0
p_far db 0x28, 0, 0x7f, 0, 0, 0, 0, 0, 1, 0, 0, 0
stood db 0
t_may db 'cd may ',0
t_read db 'cd read ',0
t_who db 'cd who ',0
t_far db 'cd far ',0
t_end db 'REACT END',0
    times 2048-($-$$) db 0
