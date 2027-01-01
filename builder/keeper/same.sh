# same.sh DIR: compile all six and print a fingerprint of the machine code only
cd $1; for w in golem needle lantern eye spider mantle; do python3 builder/pack.py . $w.c /tmp/s.c /tmp/s_tree; sed '/^\/\/#script needle\/own\//,$d' /tmp/s.c > /tmp/s1.c
clang -target x86_64-unknown-windows -std=gnu11 -O1 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -mno-sse -Wall -Wextra -Werror -Wno-pointer-sign -c /tmp/s1.c -o /tmp/s.obj && lld-link -subsystem:efi_application -entry:efi_main -nodefaultlib -timestamp:0 -out:/tmp/s.efi /tmp/s.obj && echo "$w $(md5sum </tmp/s.efi)"; done
