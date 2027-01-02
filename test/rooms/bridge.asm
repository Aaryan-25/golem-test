; bridge.asm: the way between the big side and the small room (mantle/walls/second.c), in the processor's own words. nasm -f bin bridge.asm gives the bytes that stand there
; (o_bridge), and nasm -DORDERS -f bin bridge.asm the two orders of the small room that look first (o_careful).
; The bridge lies in both trees of pages, at the same place: its first page is this program, the second one the numbers (NUM), the third the list for mishaps, the fourth the pile for mishaps.
bits 64
%ifndef ORDERS
%define NUM(x) [rel in_ + 4096 + x]
%define BIG_CR3 0
%define BIG_CR0 8
%define BIG_CR4 16
%define BIG_RSP 24
%define SMALL_CR3 32
%define SMALL_CR0 40
%define SMALL_CR4 48
%define SMALL_RSP 56
%define BIG_LIST 64
%define SMALL_LIST 80
%define WHY 96
%define AT 104
%define PLACE 112
%define MORE 120
; IN: the big side goes into the small room. It comes back here behind its own call, when the small room asks for something, or stumbled.
in_: pushfq
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 cli                            ; nothing interrupts on the small side
 mov NUM(BIG_RSP),rsp
 lidt NUM(SMALL_LIST)           ; its own list for mishaps
 mov rax,NUM(SMALL_CR0)
 mov cr0,rax
 mov rax,NUM(SMALL_CR4)         ; (without "global": this throws away the lasting ways too)
 mov cr4,rax
 mov rsp,NUM(SMALL_RSP)
 mov rax,NUM(SMALL_CR3)
 mov cr3,rax                    ; the small tree
 jmp back
times 128-($-in_) int3
; OUT: the small room asks for something. rax = 0 when the answer is there.
out_: pushfq
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 mov rdx,rsp
 xor ecx,ecx
 mov rax,NUM(BIG_CR3)
 mov cr3,rax
 mov NUM(SMALL_RSP),rdx
big: mov NUM(WHY),rcx
 mov rax,NUM(BIG_CR4)
 mov cr4,rax
 mov rax,NUM(BIG_CR0)
 mov cr0,rax
 lidt NUM(BIG_LIST)
 mov rsp,NUM(BIG_RSP)
back: xor eax,eax
 pop r15
 pop r14
 pop r13
 pop r12
 pop rdi
 pop rsi
 pop rbp
 pop rbx
 popfq
 ret
; A MISHAP in the small room: which one, where, and for which place. Then out, and that room is over.
mishap: pop rcx
 add ecx,256
 pop r8
 pop r9
 mov r10,cr2
 mov rax,NUM(BIG_CR3)
 mov cr3,rax
 mov NUM(AT),r9
 mov NUM(PLACE),r10
 mov NUM(MORE),r8
 jmp big
times 320-($-in_) int3
; number 2 (NMI): only counted, at the beginning of the pile for mishaps, and on it goes
nmi: lock inc qword [rel in_ + 3*4096]
 iretq
times 336-($-in_) int3
; the others, 16 bytes each. Some bring a number with them, the others get a 0
%assign i 0
%rep 32
s%+i:
%if !(i==8 || (i>=10 && i<=14) || i==17 || i==21 || i==29 || i==30)
 push byte 0
%endif
 push byte i
 jmp mishap
times 336+16*(i+1)-($-in_) int3
%assign i i+1
%endrep
%else
; THE TWO ORDERS THAT LOOK FIRST. They lie in the page with the small room's orders, at 1024, and the table of lines that may be written at 2048.
; write a line of the notebook: only if the table has a 1 for it
w_: mov eax,ecx
 shr eax,1
 jc no_
 cmp eax,0x4000
 jae no_
 bt dword [rel w_ + 1024],eax
 jnc no_
 vmwrite rcx,rdx
 setbe al
 movzx eax,al
 ret
times 64-($-w_) int3
; change one of the processor's own numbers: only the room's own for quick calls, and "a part is broken: I know"
n_: lea eax,[rcx+0x3fffff7f]   ; (minus c0000081)
 cmp eax,3
 jbe yes_
 lea eax,[rcx+0x3ffffefe]   ; (minus c0000102)
 cmp eax,1
 jbe yes_
 cmp ecx,0x17a
 jne no_
yes_: mov rax,rdx
 shr rdx,32
 wrmsr
 ret
no_: ud2
%endif
