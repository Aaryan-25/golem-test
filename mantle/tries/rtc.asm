; rtc.asm: a tiny program for the small Linux: asks its driver of the clock chip to be told each second (that uses the alarm and line 8), and waits three times. nasm -f bin rtc.asm; test/rooms/fake.c (WHAT=6) types it in.
bits 64
org 0x400000
    db 0x7f, "ELF", 2, 1, 1, 0
    dq 0
    dw 2, 62
    dd 1
    dq start, 64, 0
    dd 0
    dw 64, 56, 1, 0, 0, 0
    dd 1, 5
    dq 0, 0x400000, 0x400000, end - $$, end - $$, 4096
start:
    mov al, 2                       ; open
    mov edi, name
    syscall
    xchg ebx, eax
    push 16                         ; ioctl: RTC_UIE_ON
    pop rax
    mov edi, ebx
    mov esi, 0x7003
    syscall
    test eax, eax
    js out_
    push 3
    pop rbp
again:
    xor eax, eax                    ; read: waits until it called
    mov edi, ebx
    push rax
    mov rsi, rsp
    push 8
    pop rdx
    syscall
    cmp eax, 8
    jne out_
    dec ebp
    jnz again
    xor eax, eax
out_:
    xchg edi, eax
    push 60
    pop rax
    syscall
name: db "/dev/rtc0", 0
end:
