TARGET = pocketclock
OBJS = main.o
CFLAGS = -I../common -O2 -G0 -Wall -fno-math-errno -fno-builtin-printf
BUILD_PRX = 1
PRX_EXPORTS = exports.exp
USE_KERNEL_LIBC = 1
USE_KERNEL_LIBS = 1
LIBS = -lpspsystemctrl_kernel -lpspdisplay_driver -lpspctrl_driver -lpsppower_driver -lpsprtc_driver -lpspdebug
PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
