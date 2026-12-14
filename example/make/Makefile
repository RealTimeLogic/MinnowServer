
#General macros
EMPTY :=
SPACE := $(EMPTY) $(EMPTY)

ifndef XCOMPILE
export CC := gcc
endif

export O := .o
export IFT := -I
export OFT := -o$(SPACE)
export LNKOFT := -o$(SPACE)
export LIBPFX := lib
export LIBEXT := .a
CFLAGS+=$(XCFLAGS)
CFLAGS+=-Wall -c -MMD -MP
ifeq (debug,$(build))
CFLAGS += -g
else
CFLAGS += -Os -O3
endif

# Enable IoT mode and connect to the test server minnow.realtimelogic.com
# See documention for details. 
ifdef IOT
CFLAGS += -DUSE_SMQ '-DSMQ_DOMAIN="minnow.realtimelogic.com"'
endif

#Prints info in console
CFLAGS += -DXPRINTF

# Select HTTP explicitly with USE_SHARKSSL=0 when both ports are installed.
USE_SHARKSSL ?= $(if $(wildcard ../../../SharkSSL/src/SharkSSL.c),1,0)
SMQ_ROOT ?= ../../../SMQ/C
PLAT ?= Posix
# All callers must see the same MSLib.h as the local MSLib.c.
CFLAGS += $(IFT)../../src
VPATH=../../../JSON/src:../../src:../src
ifneq ($(filter-out 0,$(USE_SHARKSSL)),)
MODE = https
CFLAGS += -DSHARKSSL_USE_SHA1=1 -fno-strict-aliasing
CFLAGS += $(IFT)../../../SharkSSL/inc/arch/$(PLAT) $(IFT)../../../SharkSSL/src/arch/$(PLAT)
CFLAGS += $(IFT)../../../JSON/inc $(IFT)../../../SharkSSL/inc $(IFT)../../../SharkSSL/examples
VPATH+=../../../SharkSSL/src
ifeq ($(PLAT),Posix)
CFLAGS += -pthread
EXTRALIBS += -pthread
endif
else
MODE = http
CFLAGS += -DB_LITTLE_ENDIAN $(IFT)$(SMQ_ROOT)/src/arch/$(PLAT)
CFLAGS += $(IFT)$(SMQ_ROOT)/src $(IFT)$(SMQ_ROOT)/examples $(IFT)../../../JSON/inc
VPATH+=$(SMQ_ROOT)/src
endif

ODIR ?= obj/$(MODE)$(if $(IOT),-iot)

# Implicit rules for making .o files from .c files
$(ODIR)/%$(O) : %.c | $(ODIR)
	$(CC) $(CFLAGS) $(OFT)$@ $<

JSON_SOURCE = AllocatorIntf.c \
	BaAtoi.c \
	BufPrint.c \
	JEncoder.c \
	JParser.c \
	JVal.c

SOURCE = $(JSON_SOURCE) \
	selib.c \
	MSLib.c \
	index.c \
	JsonStaticAlloc.c \
	MinnowRefPlatMain.c

# The application can also define USE_SMQ in MinnowRefPlatMain.c.
ifeq ($(MODE),https)
# Build JSON with its own TargConfig.h and matching BufPrint.h.
$(JSON_SOURCE:%.c=$(ODIR)/%$(O)): CFLAGS := $(IFT)../../../JSON/inc $(CFLAGS)
SOURCE += SharkSSL.c SharkMQ.c
else
SOURCE += SMQClient.c
endif


OBJ := $(SOURCE:%.c=$(ODIR)/%$(O))

.PHONY: minnow packwwwifchanged packwww clean help

help:
	@echo "make minnow  -> Build the Minnow Server reference example"
	@echo "make minnow USE_SHARKSSL=0 -> HTTP and WebSockets using the SMQ socket port"
	@echo "make minnow USE_SHARKSSL=1 -> HTTPS and secure WebSockets using SharkSSL"
	@echo "make packwww -> Upload www to realtimelogic.info and replace ../src/index.c"
	@echo "make minnow AUTO_PACKWWW=0 -> Use ../src/index.c without uploading www"
	@echo "make clean   -> Remove object files and executable"
	@echo "Build with debug information: make minnow build=debug"


minnow: $(OBJ)
	$(CC) $(LNKOFT)$@ $(OBJ) $(EXTRALIBS)

-include $(OBJ:$(O)=.d)

packwwwifchanged: ../src/index.c

# A newer web file normally triggers an upload. Disable just this rule
# for offline builds so Make still recompiles a replaced index.c.
ifneq ($(AUTO_PACKWWW),0)
WWWDIRS := $(shell find ../../www -type d)
WWWFILES = $(foreach dir,$(WWWDIRS),$(wildcard $(dir)/*))
../src/index.c: $(WWWFILES)
	$(MAKE) packwww
endif

packwww:
	@mkdir -p obj
	@rm -f obj/www.zip obj/index.c
	@echo "Zipping the 'www' directory...."
	cd ../..&&zip -r example/make/obj/www.zip www
	@echo "Uploading the zipped 'www' directory to the HTML amalgamator..."
	cd obj && curl --fail --show-error --progress-bar -F download=true -F jsc=SIMPLE \
		-F zip=true -F upload=@www.zip https://realtimelogic.info/htmla/ --output index.c
	@grep -q '^static const U8 indexPage\[\]' obj/index.c && grep -q '^fetchPage(' obj/index.c || { \
		echo "Unexpected response from the HTML amalgamator. Keeping ../src/index.c." >&2; exit 1; }
	@echo "Replacing ../src/index.c with the new amalgamated file"
	mv obj/index.c ../src/

$(ODIR):
	mkdir -p $(ODIR)

clean:
	rm -rf minnow obj
