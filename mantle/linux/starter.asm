; the starter in sector 0: loads Linux with nothing but BIOS calls
bits 16
org 0x7c00
 cli
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,0x7c00
 sti
 cld
 mov [drive],dl
 mov si,hello
 call say
 ; which way of reading does this BIOS know?
 mov ah,0x41
 mov bx,0x55aa
 int 0x13
 jc bad
 cmp bx,0xaa55
 jne bad
 ; the line of words: sector 1 to 9000:e000. Linux's starter: from sector 2 to 9000:0

 mov word [p_off],0xe000
 mov word [p_seg],0x9000
 mov word [p_n],1
 call read
 mov ax,[old]
 mov [p_n],ax
 mov word [p_off],0
 call read
 ; Linux itself: 64 sectors at a time to 1000:0, and from there up to 1 MB
 mov word [p_seg],0x1000
 mov word [p_n],64
next:
 mov al,'.'
 call letter
 call read
 mov ah,0x87
 mov cx,16384
 mov si,parts
 int 0x15
 jc bad
 add word [dest],0x8000
 adc byte [dest+2],0
 dec word [rounds]
 jnz next
 mov ax,0x9000
 mov ds,ax
 mov es,ax
 mov byte [0x210],0xff
 or byte [0x211],0x80
 mov word [0x224],0xde00
 mov dword [0x228],0x9e000
 cli
 mov ss,ax
 mov sp,0xe000
 jmp 0x9020:0
read:
 mov ah,0x42
 mov dl,[drive]
 mov si,packet
 int 0x13
 jc bad
 mov ax,[p_n]
 add [p_first],ax
 adc word [p_first+2],0
 ret
bad:
 mov si,sorry
 call say
stop:
 hlt
 jmp stop
say:
 lodsb
 or al,al
 jz said
 call letter
 jmp say
said: ret
letter:
 mov ah,0x0e
 mov bx,7
 int 0x10
 ret
hello: db "Loading Linux from this disk ",0
sorry: db 13,10,"The disk can't be read.",0
drive: db 0
align 4
packet: db 16,0
p_n: dw 0
p_off: dw 0
p_seg: dw 0
p_first: dq 1
parts: times 16 db 0
 dw 0xffff,0
 db 1,0x93,0,0
 dw 0xffff
dest: dw 0
 db 0x10,0x93,0,0
 times 16 db 0
times 500-($-$$) db 0
old: dw 0
rounds: dw 0
 dw 0,0,0
 dw 0xaa55
