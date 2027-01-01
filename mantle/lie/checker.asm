; checker.asm: the program in the room of "mantle lie": it asks what programs ask that want to know if they're in a pretend PC. It only looks, and writes down what it got, from 600 (hex) on.
; mantle/lie.c says what each answer means. nasm -f bin checker.asm -o c; the bytes are in lie.c.
bits 32
org 0x1000
    mov esp, 0x8000
    lgdt [gdt_]
    lidt [idt_]
    ; 1. the processor: is there the bit "pretend", and who answers at 40000000?
    mov eax, 1
    cpuid
    mov [0x600], ecx
    mov [0x604], ebx
    mov eax, 0x40000000
    xor ecx, ecx
    cpuid
    mov [0x610], eax
    mov [0x614], ebx
    mov [0x618], ecx
    mov [0x61c], edx
    xor eax, eax
    cpuid
    mov [0x608], eax
    xor ecx, ecx
    cpuid                       ; the highest question there is: a real one answers the same at 40000000
    mov [0x620], eax
    mov [0x624], ebx
    mov [0x628], ecx
    mov [0x62c], edx
    mov edi, 0x640              ; its name
    mov esi, 0x80000002
name:
    mov eax, esi
    cpuid
    stosd
    mov eax, ebx
    stosd
    mov eax, ecx
    stosd
    mov eax, edx
    stosd
    inc esi
    cmp esi, 0x80000005
    jne name
    ; 2. the time: how long takes the question, how long a hundred ordinary orders? The best of 32 tries
    mov dword [0x680], -1
    mov dword [0x684], -1
    mov ebp, 32
again:
    rdtsc
    mov esi, eax
    xor eax, eax
    cpuid
    rdtsc
    sub eax, esi
    js back
    cmp eax, [0x680]
    jae n1
    mov [0x680], eax
n1: rdtsc
    mov esi, eax
    mov ecx, 100
l:  dec ecx
    jnz l
    rdtsc
    sub eax, esi
    cmp eax, [0x684]
    jae n2
    mov [0x684], eax
n2: dec ebp
    jnz again
    jmp time_done
back:
    inc dword [0x688]           ; time went backwards!
    dec ebp
    jnz again
time_done:
    ; 3. where are the processor's lists, and is there a task?
    sgdt [0x690]
    sidt [0x698]
    str [0x6a0]
    ; 4. the order "call who made this room" (both makers' ones). A PC without rooms says: there's no such order (6)
    mov dword [0x5f0], v1
    mov dword [0x6a4], -1
    vmcall
v1: mov eax, [0x5f4]
    mov [0x6a4], eax
    mov dword [0x5f4], 0
    mov dword [0x5f0], v2
    db 0x0f, 0x01, 0xd9
v2: mov eax, [0x5f4]
    mov [0x6a8], eax
    ; 5. "tell me at each step", over an order that stops the room: the next step told must be the one right behind it
    mov dword [0x5f4], 0
    mov dword [0x5f0], t3
    pushf
    or dword [esp], 0x100
    xor eax, eax
    popf
    cpuid
t2: nop
    nop
t3: mov eax, [0x5f8]
    sub eax, t2
    mov [0x6ac], eax
    ; 6. doors that only pretend PCs have
    mov eax, 0x564d5868
    xor ebx, ebx
    mov ecx, 10
    mov edx, 0x5658
    in eax, dx
    mov [0x6b0], eax
    mov [0x6b4], ebx
    mov edx, 0x510
    xor eax, eax
    out dx, ax
    inc edx
    in al, dx
    mov [0x6b8], al
    mov edx, 0xe9
    in al, dx
    mov [0x6b9], al
    ; 7. outside its memory: does nothing really stay nothing after somebody wrote there?
    mov dword [0xd0000010], 0x12345678
    mov eax, [0xd0000010]
    mov [0x6bc], eax
    mov eax, [0xd4000010]
    mov [0x6c0], eax
    ; 8. the list of parts: who made them? 32 on the first row
    mov edi, 0x700
    mov esi, 0x80000000
pci:
    mov eax, esi
    mov edx, 0xcf8
    out dx, eax
    mov edx, 0xcfc
    in eax, dx
    stosd
    add esi, 0x800
    cmp esi, 0x80010000
    jne pci
    ; 9. the disk's name
    mov edx, 0x1f6
    mov al, 0xa0
    out dx, al
    inc edx
    mov al, 0xec
    out dx, al
    mov ecx, 1000
w:  in al, dx
    cmp al, 0xff
    je end
    test al, 8
    jnz got
    dec ecx
    jnz w
    jmp end
got:
    mov edx, 0x1f0
    mov edi, 0xa00
    mov ecx, 256
    rep insw
    mov dword [0x6c4], 1
end:
    mov dword [0x6c8], 1        ; "I got to the end"
    cli
    hlt
    align 8
oops6:
    mov dword [0x5f4], 6
    jmp on
oops13:
    mov dword [0x5f4], 13
    add esp, 4
on: mov eax, [0x5f0]
    mov [esp], eax
    iret
step:                           ; told at a step: remember where the first time, and stop telling
    cmp dword [0x5f4], 0
    jne s2
    push eax
    mov eax, [esp + 4]
    mov [0x5f8], eax
    pop eax
    mov dword [0x5f4], 1
s2: and dword [esp + 8], 0xfffffeff
    iret
    align 8
list:
    dq 0, 0xcf9b000000ffff, 0xcf93000000ffff
gdt_: dw 23
    dd list
idt_: dw 14 * 8 - 1
    dd traps
    align 8
%macro trap 1
    dw %1 - $$ + 0x1000, 8, 0x8e00, 0
%endmacro
traps:
    dq 0
    trap step
    times 4 dq 0
    trap oops6
    times 6 dq 0
    trap oops13
