
TARGET = EBOOT
OBJS = main.o

PSPSDK := $(shell psp-config --pspsdk-path)

CFLAGS = -G0 -Wall -O2
BUILD_PRX = 1
PSP_FW_VERSION = 660

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Most Wanted Street PSP

LIBS = -lpspgu -lpspge -lpspdisplay -lpspctrl
include $(PSPSDK)/lib/build.mak

