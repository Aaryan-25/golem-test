; react.asm: a harmless little disk that asks what the starter of ReactOS (and of Windows) asks before the system comes: test/rooms/react.sh. Each line on the screen ends with 1 (as it should be) or 0.
; At the end the same BIOS is called from the "old way inside the new one" (v86, with pages on), as ReactOS does to change the picture.
; unless X: the BIOS said "that went wrong": go to X, and the line there gets a 0 (sp is never 0, so the comparison says "not equal").
%macro unless 1
    jnc %%fine
    cmp sp, 0
    jmp %1
%%fine:
%endmacro
org 0x7c00
bits 16
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    sti
    cld
    mov ax, 0x0208                  ; the rest of this program
    mov bx, 0x7e00
    mov cx, 2
    mov dh, 0
    int 0x13
    jnc more
    hlt
    times 510-($-$$) db 0
    dw 0xaa55
more:
    ; memory: the list
    xor ebx, ebx
    xor bp, bp
.m: mov eax, 0xe820
    mov edx, 0x534d4150
    mov ecx, 24
    mov di, 0x5000
    int 0x15
    jc .me
    cmp eax, 0x534d4150
    jne .me
    inc bp
    test ebx, ebx
    jnz .m
.me: cmp bp, 4
    mov si, t_mem
    call says
    ; the list of parts, through the BIOS
    mov ax, 0xb101
    xor edx, edx
    int 0x1a
    unless .p1
    cmp edx, 0x20494350
    jne .p1
    cmp ax, 1
    jne .p1
    cmp cl, 0
.p1: mov si, t_pci
    call says
    mov ax, 0xb103                  ; a disk's chip (its kind: 010180)
    mov ecx, 0x010180
    xor si, si
    int 0x1a
    unless .p2
    cmp bx, 7*8+1
.p2: mov si, t_find
    call says
    mov ax, 0xb10a                  ; who made it?
    mov bx, 7*8+1
    mov di, 0
    int 0x1a
    unless .p3
    cmp ecx, 0x71118086
.p3: mov si, t_who
    call says
    mov ax, 0xb102                  ; a part that isn't there
    mov cx, 0x1234
    mov dx, 0x1234
    xor si, si
    int 0x1a
    mov si, t_none
    jnc .no
    cmp ah, 0x86
    jmp .p4
.no: cmp si, 0
.p4: call says
    mov ax, 0xb109                  ; two bytes from an uneven place: no
    mov bx, 0
    mov di, 1
    int 0x1a
    mov si, t_odd
    jnc .n5
    cmp ah, 0x87
    jmp .p5
.n5: cmp si, 0
.p5: call says
    ; the keyboard: what are you? With the BIOS's settings it must say fa ab 41
    cli
    mov al, 0xf2
    out 0x60, al
    call get
    mov bh, al
    call get
    mov bl, al
    call get
    mov dl, al
    in al, 0x64                     ; (what the pulled line still wants)
    sti
    cmp bx, 0xfaab
    jne .k
    cmp dl, 0x41
.k: mov si, t_key
    call says
    ; the mouse: its wire is cut (74 = as ReactOS does it), then it's asked what it is. The question alone switches the wire on again: fa, 00
    cli
    mov al, 0x60
    out 0x64, al
    mov al, 0x74
    out 0x60, al
    mov al, 0xd4
    out 0x64, al
    mov al, 0xf2
    out 0x60, al
    in al, 0x64
    mov dl, al
    call get
    mov bh, al
    call get
    mov bl, al
    mov al, 0x60
    out 0x64, al
    mov al, 0x45
    out 0x60, al
    sti
    cmp dl, 0x35
    jne .mo
    cmp bx, 0xfa00
.mo: mov si, t_mouse
    call says
    ; big pictures: is there a mode with its picture in one piece?
    mov ax, 0x4f00
    mov di, 0x5000
    mov dword [di], 'VBE2'
    int 0x10
    cmp ax, 0x4f
    jne .v
    cmp dword [0x5000], 'VESA'
    jne .v
    mov ax, 0x4f01
    mov cx, 0x4114
    mov di, 0x5000
    int 0x10
    cmp ax, 0x4f
    jne .v
    mov ax, [0x5000]
    and ax, 0x80
    cmp ax, 0x80
.v: mov si, t_vesa
    call says
    ; v86: pages (all of the first 4 MB where it is), a task, and the first of the four rings above us
    cli
    mov edi, 0x20000
    mov ax, 0x2000
    mov es, ax
    xor di, di
    mov dword [es:di], 0x21007
    mov eax, 0x7
    mov di, 0x1000
    mov cx, 1024
.g: stosd
    add eax, 0x1000
    loop .g
    xor ax, ax
    mov es, ax
    mov di, tss                     ; (which calls go straight to the old list: all of them. Which ports: all)
    mov cx, (tss_end-tss)/2
    rep stosw
    mov dword [tss+4], 0x7000
    mov word [tss+8], 0x10
    mov word [tss+102], 136
    mov byte [tss_end], 0xff
    mov di, idt + 14*8              ; who looks after a missing page: brings, below
    mov word [di], brings
    mov word [di+2], 8
    mov dword [di+4], 0x00008e00
    push word 0x2000
    pop es
    mov dword [es:0x1000+0x50*4], 0 ; this page isn't there yet
    push word 0
    pop es
    lidt [idtr]
    lgdt [gdtr]
    mov eax, 0x20000
    mov cr3, eax
    mov eax, cr4
    or al, 1
    mov cr4, eax
    mov eax, cr0
    or eax, 0x80000001
    mov cr0, eax
    jmp 8:p32
bits 32
p32: mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov esp, 0x7000
    mov ax, 0x18
    ltr ax
    push 0
    push 0
    push 0
    push 0
    push 0
    push 0x7c00
    push 0x23002                    ; (v86, and it may use ports)
    push 0
    push v86
    iretd
brings: push eax
    mov ax, 0x10
    mov ds, ax
    inc dword [brought]
    mov dword [0x21000+0x50*4], 0x50007
    mov eax, cr3
    mov cr3, eax
    pop eax
    add esp, 4
    iretd
bits 16
v86: mov ax, 0x1a00
    int 0x10
    cmp al, 0x1a
    mov si, t_v86
    call says
    mov ax, 0xb101
    int 0x1a
    cmp edx, 0x20494350
    mov si, t_v86p
    call says
    mov ax, 0x5000                  ; the big pictures' list, to a page that comes only when it's touched
    mov es, ax
    xor di, di
    mov ax, 0x4f00
    int 0x10
    cmp dword [es:0], 'VESA'
    jne .pg
    cmp dword [brought], 1
.pg: mov si, t_page
    call says
    mov si, t_end
    call text
    jmp $
get: mov cx, 0
.w: in al, 0x64
    test al, 1
    loopz .w
    in al, 0x60
    ret
; says: the words at si, and 1 if the last comparison was equal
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
t_mem db 'memory ',0
t_pci db 'parts ',0
t_find db 'find ',0
t_who db 'who ',0
t_none db 'none ',0
t_odd db 'odd ',0
t_key db 'keyboard ',0
t_mouse db 'mouse ',0
t_vesa db 'vesa ',0
t_v86 db 'v86 picture ',0
t_v86p db 'v86 parts ',0
t_page db 'v86 page ',0
brought dd 0
idt equ 0xc000
idtr: dw 15*8-1
    dd idt
t_end db 'REACT END',0
align 8
gdt: dq 0, 0x00cf9b000000ffff, 0x00cf93000000ffff
    dw 8400, tss
    db 0, 0x89, 0, 0
gdtr: dw 31
    dd gdt
tss equ 0x9000
tss_end equ tss + 136 + 8192
    times 9*512-($-$$) db 0
    times 128*1024-($-$$) db 0
