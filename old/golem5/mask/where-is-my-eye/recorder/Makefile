# The watcher is compiled for the kernel's little machine (bpf), turned into a C header (watch.skel.h) by bpftool, and
# carried inside the recorder: one program, nothing else to install.
CC ?= cc
BPF_CLANG ?= clang
BPF_CFLAGS ?=
recorder: recorder.c watch.skel.h events.h
	$(CC) -O2 -g -Wall -o $@ recorder.c $(CFLAGS) $(LDFLAGS) -lbpf
watch.skel.h: watch.bpf.o
	bpftool gen skeleton $< name watch_bpf > $@
watch.bpf.o: watch.bpf.c events.h
	$(BPF_CLANG) -O2 -g -target bpf -D__TARGET_ARCH_x86 -Wall -Wno-gnu-variable-sized-type-not-at-end $(BPF_CFLAGS) -c $< -o $@
