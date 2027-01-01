; go.asm: the order DO_GO of mantle/chips/orders.c, in the processor's own words. nasm -f bin go.asm gives the bytes that stand there.
bits 64
go: pushfq
 push rbx
 push rbp
 push rsi
 push rdi
 push r12
 push r13
 push r14
 push r15
 cli
 push r8
 push rcx
 mov eax,0x6c14
 vmwrite rax,rsp
 lea r9,[rel wake]
 mov eax,0x6c16
 vmwrite rax,r9
 mov r10,rdx
 xor edx,edx
 mov eax,r8d
 test eax,eax
 jz .f
 xrstor64 [rcx+0x400]
 mov rax,[rcx+136]
 test eax,eax
 jz .g
 mov r9,rcx
 xor ecx,ecx
 xsetbv
 mov rcx,r9
 jmp .g
.f: fxrstor64 [rcx+0x400]
.g: mov rax,[rcx+128]
 mov cr2,rax
 cmp dword [rcx+144],0          ; are the processor's own scratch places to be emptied? (mantle/keeping/fresh.c)
 jz .n
 mov eax,ds
 push rax
 verw word [rsp]
 pop rax
.n: test r10,r10
 mov rax,[rcx]
 mov rdx,[rcx+16]
 mov rbx,[rcx+24]
 mov rbp,[rcx+40]
 mov rsi,[rcx+48]
 mov rdi,[rcx+56]
 mov r8,[rcx+64]
 mov r9,[rcx+72]
 mov r10,[rcx+80]
 mov r11,[rcx+88]
 mov r12,[rcx+96]
 mov r13,[rcx+104]
 mov r14,[rcx+112]
 mov r15,[rcx+120]
 mov rcx,[rcx+8]
 jnz .again
 vmlaunch
 jmp .no
.again: vmresume
.no: pop rcx
 pop r8
 mov ebx,1
 jmp big
wake: push rax
 mov rax,[rsp+8]
 mov [rax+8],rcx
 pop rcx
 mov [rax],rcx
 mov [rax+16],rdx
 mov [rax+24],rbx
 mov [rax+40],rbp
 mov [rax+48],rsi
 mov [rax+56],rdi
 mov [rax+64],r8
 mov [rax+72],r9
 mov [rax+80],r10
 mov [rax+88],r11
 mov [rax+96],r12
 mov [rax+104],r13
 mov [rax+112],r14
 mov [rax+120],r15
 mov rcx,cr2
 mov [rax+128],rcx
 cmp dword [rax+144],0
 jz .w
 mov ecx,16                     ; fill the list of "where do I return to" with places that lead nowhere
.r: call .r1
.t: pause
 lfence
 jmp .t
.r1: call .r2
.u: pause
 lfence
 jmp .u
.r2: dec ecx
 jnz .r
 add rsp,256
.w: pop rcx
 pop r8
 xor ebx,ebx
big: mov r9,rcx
 xor edx,edx
 mov eax,r8d
 test eax,eax
 jz .f
 mov r10,[rcx+136]
 test r10d,r10d
 jz .s
 xor ecx,ecx
 xsetbv
.s: xsave64 [r9+0x400]
 jmp .g
.f: fxsave64 [r9+0x400]
.g: fninit
 push 0x1f80
 ldmxcsr [rsp]
 pop rax
 mov eax,ebx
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
