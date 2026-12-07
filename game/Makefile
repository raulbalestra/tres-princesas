#---------------------------------------------------------------------------------
# As Três Princesas - O Reino Perdido  (Nintendo Wii, devkitPPC + libogc + GRRLIB)
# Built inside the "tres-princesas-build" Docker image; see ../Makefile and ../scripts.
#---------------------------------------------------------------------------------
.SUFFIXES:
ifeq ($(strip $(DEVKITPPC)),)
$(error "Please set DEVKITPPC in your environment. export DEVKITPPC=<path to>devkitPPC")
endif

include $(DEVKITPPC)/wii_rules

TARGET		:=	tres-princesas
BUILD		:=	build
SOURCES		:=	source source/core source/render source/audio source/game source/scenes
DATA		:=	data
INCLUDES	:=	source source/gen source/core source/render source/audio source/game source/scenes

# DEBUG=1 enables the on-screen debug overlay by default and UDP network logging.
# NETLOG_HOST=192.168.0.x sets the PC that runs tools/netlog.py (port 5577).
DEBUG		?=	0
NETLOG_HOST	?=	0.0.0.0
GIT_REV		?=	dev

CFLAGS	= -g -O2 -Wall -Wno-unused-function -std=gnu11 $(MACHDEP) $(INCLUDE) \
		  -DGAME_DEBUG=$(DEBUG) -DNETLOG_HOST=\"$(NETLOG_HOST)\" -DGAME_REV=\"$(GIT_REV)\"
CXXFLAGS	=	$(CFLAGS)
LDFLAGS	=	-g $(MACHDEP) -Wl,-Map,$(notdir $@).map

LIBS	:=	-lgrrlib -lpngu -lpng -ljpeg -lz -lfreetype -lbz2 -lbrotlidec -lbrotlicommon \
			-lvorbisidec -logg -lasnd -lfat -lwiiuse -lbte -logc -lm
LIBDIRS	:=	$(PORTLIBS)

#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------
export OUTPUT	:=	$(CURDIR)/$(TARGET)
export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) $(foreach dir,$(DATA),$(CURDIR)/$(dir))
export DEPSDIR	:=	$(CURDIR)/$(BUILD)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))
export LD	:=	$(CC)
export OFILES_BIN	:=	$(addsuffix .o,$(BINFILES))
export OFILES_SOURCES := $(CFILES:.c=.o)
export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)
export HFILES := $(addsuffix .h,$(subst .,_,$(BINFILES)))

export INCLUDE	:=	$(foreach dir,$(INCLUDES), -iquote $(CURDIR)/$(dir)) \
					$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
					-I$(CURDIR)/$(BUILD) -I$(LIBOGC_INC)
export LIBPATHS	:= -L$(LIBOGC_LIB) $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean
$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(OUTPUT).elf $(OUTPUT).dol

#---------------------------------------------------------------------------------
else
DEPENDS	:=	$(OFILES:.o=.d)

$(OUTPUT).dol: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)
$(OFILES_SOURCES) : $(HFILES)

%.png.o %_png.h : %.png
	@echo $(notdir $<)
	@$(bin2o)
%.ogg.o %_ogg.h : %.ogg
	@echo $(notdir $<)
	@$(bin2o)
%.pcm.o %_pcm.h : %.pcm
	@echo $(notdir $<)
	@$(bin2o)

-include $(DEPENDS)
endif
