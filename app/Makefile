TARGET = settings
OBJS = main.o
CFLAGS = -O2 -G0 -Wall -I../common
LIBS = -lpspdebug -lpsppower -lm -lpsprtc
BUILD_PRX = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PocketClock Settings
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_PIC1 = PIC1.PNG
PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
