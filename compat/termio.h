/* Local compat shim: glibc >= 2.30 no longer ships <termio.h>, and newer
 * glibc also dropped struct termio from <bits/ioctl-types.h>. The kernel
 * ABI behind TCGETA/TCSETA is unchanged; the struct below mirrors
 * <asm-generic/termios.h>, which cannot be included next to glibc's
 * <termios.h>. */
#ifndef TIERRA_COMPAT_TERMIO_H
#define TIERRA_COMPAT_TERMIO_H
#include <termios.h>
#include <sys/ioctl.h>
#ifndef NCC
#define NCC 8
#endif
struct termio {
	unsigned short c_iflag;
	unsigned short c_oflag;
	unsigned short c_cflag;
	unsigned short c_lflag;
	unsigned char c_line;
	unsigned char c_cc[NCC];
};
#endif
