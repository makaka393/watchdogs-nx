// The first bytes of every thread's thread-local data: always zero, used by nothing.
//
// Ryujinx (1.4.0) expects Nintendo's own structure of a thread where a homebrew program has its thread-local data. It takes the
// 8 bytes 0x1A8 after the thread pointer for a pointer to the thread's name, and dies when a variable of ours lies there. The
// variables start 0x40 after the thread pointer, so these keep that place free. app/CMakeLists.txt puts this object first.
    .section .tdata, "awT", %progbits
    .balign 64
    .globl rex_tls_front
    .type rex_tls_front, %object
    .size rex_tls_front, 0x180
rex_tls_front:
    .zero 0x180
