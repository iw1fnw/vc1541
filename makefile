# ============================================================
# VC1541 - Unified Makefile
# Supports DOS/DJGPP and Linux
#
# Usage:
#   make                  Release build
#   make MODE=debug       Debug build
#   make test             Build and run the test program
#   make iecinfo          Build only tools/iecinfo.cc (DOS, needs GRX)
#   make VERBOSE=         Show the full command lines
#   make clean            Remove object files
#   make cleanall         Remove object files and executables
#
# Configuration (command line or environment):
#   PLATFORM              dos or linux (autodetected with uname -s)
#   MODE                  release or debug
#   TVISION               magiblot (linux default) or setsoft (dos default)
#   LIBTVDIR              tvision source/install directory
#   LIBTV                 tvision library archive
#   GRXINC                GRX include directory (only for iecinfo)
#   GRXLIB                GRX library directory (only for iecinfo)
#   SANITIZE              Linux only, e.g. SANITIZE=address
#                         (use it with MODE=debug, release is stripped)
#   CPPFLAGS CXXFLAGS     Extra flags, appended to the built-in ones
#   LDFLAGS LDLIBS        (they never replace the built-in ones)
# ============================================================

# ------------------------------------------------------------
# Platform detection
# ------------------------------------------------------------

# You can override platform detection:
#   make PLATFORM=dos
#   make PLATFORM=linux

ifndef PLATFORM
    UNAME_S := $(shell uname -s)
    ifneq ($(findstring DOS,$(UNAME_S)),)
        PLATFORM := dos
    else ifneq ($(findstring Linux,$(UNAME_S)),)
        PLATFORM := linux
    else
        $(error Cannot detect the platform: uname -s gave '$(UNAME_S)'. \
                Run make PLATFORM=dos or make PLATFORM=linux)
    endif
endif

ifneq ($(PLATFORM),dos)
ifneq ($(PLATFORM),linux)
    $(error PLATFORM must be dos or linux, not '$(PLATFORM)')
endif
endif

# ------------------------------------------------------------
# General configuration
# ------------------------------------------------------------

MODE ?= release

ifneq ($(MODE),release)
ifneq ($(MODE),debug)
    $(error MODE must be release or debug, not '$(MODE)')
endif
endif

CXX ?= g++

# Command lines are hidden by default, run make VERBOSE= to see them.
VERBOSE ?= @

OBJDIR = obj/$(MODE)

# Records the mode/platform of the last link: when it changes, the
# executables are relinked (see Build targets).
STAMP = obj/.build-$(PLATFORM)-$(MODE)

LIBTVDIR ?= $(HOME)/tvision

# Select Turbo Vision implementation according to platform.
# You can override this:
#   make TVISION=magiblot
#   make TVISION=setsoft

ifeq ($(PLATFORM),dos)
    TVISION ?= setsoft
else
    TVISION ?= magiblot
endif

# ------------------------------------------------------------
# Turbo Vision configuration
# ------------------------------------------------------------

ifeq ($(TVISION),magiblot)
    LIBTV ?= $(LIBTVDIR)/build/libtvision.a
else ifeq ($(TVISION),setsoft)
    LIBTV ?= $(LIBTVDIR)/makes/librhtv.a
else
    $(error Unknown TVISION implementation: $(TVISION))
endif

# Override these if necessary:
#   make LIBTV=/path/to/library.a

# ------------------------------------------------------------
# GRX configuration (used only by iecinfo)
# ------------------------------------------------------------

GRXINC ?= /grx249/include/
GRXLIB ?= /grx249/lib/dj2/

# ------------------------------------------------------------
# Compiler and linker flags
# ------------------------------------------------------------

PLAT_CPPFLAGS = -Iinclude \
                -I$(LIBTVDIR)/include \
                -I$(LIBTVDIR)/include/tvision   # Needed by magiblot, as it has tv.h under include/tvision

ifeq ($(PLATFORM),dos)
    PLAT_CPPFLAGS += -DMSDOS
    PLAT_CXXFLAGS  = -fno-rtti -fno-exceptions
    PLAT_LIBS      =
    EXEEXT         = .exe
else
    PLAT_CPPFLAGS += -DLINUX
    PLAT_CXXFLAGS  =
    PLAT_LIBS      = -lncursesw -lgpm
    EXEEXT         =
endif

ifeq ($(MODE),debug)
    MODE_CXXFLAGS = -O0 -g
    ifeq ($(PLATFORM),dos)
        MODE_CXXFLAGS += -gstabs+3
    endif
    MODE_LDFLAGS =
else
    MODE_CXXFLAGS = -Os
    MODE_LDFLAGS  = -s
endif

# Sanitizers (replacement for the old efence/dmalloc hooks)

SAN_FLAGS =
ifneq ($(SANITIZE),)
    ifeq ($(PLATFORM),dos)
        $(error SANITIZE is only supported on linux)
    endif
    SAN_FLAGS = -fsanitize=$(SANITIZE) -fno-omit-frame-pointer
endif

ALL_CPPFLAGS = $(PLAT_CPPFLAGS) $(CPPFLAGS)
ALL_CXXFLAGS = $(MODE_CXXFLAGS) -Wall $(PLAT_CXXFLAGS) $(SAN_FLAGS) $(CXXFLAGS)
ALL_LDFLAGS  = $(MODE_LDFLAGS) $(SAN_FLAGS) $(LDFLAGS)
ALL_LDLIBS   = $(LIBTV) $(PLAT_LIBS) $(LDLIBS)

# ------------------------------------------------------------
# Source directories
# ------------------------------------------------------------

VPATH += .
VPATH += libvfs
VPATH += io
VPATH += gui
VPATH += misc
VPATH += tools

# ------------------------------------------------------------
# Common sources
# ------------------------------------------------------------

SRCS = cmdline.cc \
       io.cc \
       bus_lpt.cc \
       bus_ser.cc \
       protocol.cc

# ------------------------------------------------------------
# VFS library sources
# ------------------------------------------------------------

LIBVFSSRCS = device.cc \
             file.cc \
             fs.cc \
             fs_arj.cc \
             fs_d64.cc \
             fs_exec.cc \
             fs_fact.cc \
             fs_lha.cc \
             fs_lnx.cc \
             fs_t64.cc \
             fs_tar.cc \
             fs_zip.cc \
             fs_zoo.cc \
             fs_zipc.cc \
             f_d64.cc \
             debug.cc \
             util.cc \
             vector.cc

# ------------------------------------------------------------
# Platform specific sources
# ------------------------------------------------------------

ifeq ($(PLATFORM),dos)
    SRCS       += cable.cc \
                  io_dos.cc \
                  io_dos_t.cc \
                  ser_dos.cc \
                  lpt.cc
    LIBVFSSRCS += dev_dos.cc \
                  fs_dos.cc
else
    SRCS       += io_linux.cc \
                  ser_lnx.cc
    LIBVFSSRCS += dev_unx.cc \
                  fs_unix.cc
endif

# ------------------------------------------------------------
# Main application
# ------------------------------------------------------------

DESTSRCS = main.cc \
           gui.cc \
           guidebug.cc

# ------------------------------------------------------------
# Initialization
# ------------------------------------------------------------

INITSRCS = exithook.cc

# ------------------------------------------------------------
# Test application
# ------------------------------------------------------------

TESTSRCS = test.cc

# ------------------------------------------------------------
# iecinfo (IEC bus monitor, DOS only)
# ------------------------------------------------------------

IECINFOSRCS = iecinfo.cc \
              cmdline.cc \
              debug.cc \
              pcx.cc \
              util.cc \
              lptdetct.cc

# ------------------------------------------------------------
# Executables
# ------------------------------------------------------------

# On DOS the extension is given explicitly: with a bare -o name, DJGPP
# leaves the intermediate COFF file next to the .exe.
DEST = vc1541_2$(EXEEXT)
# The test program is built in the object directory: use make test
TEST = $(OBJDIR)/t$(EXEEXT)
# Not built by default: use make iecinfo
IECINFO = iecinfo.exe

# ------------------------------------------------------------
# Object files
# ------------------------------------------------------------

OBJS       = $(SRCS:%.cc=$(OBJDIR)/%.o)
LIBVFSOBJS = $(LIBVFSSRCS:%.cc=$(OBJDIR)/%.o)
DESTOBJS   = $(DESTSRCS:%.cc=$(OBJDIR)/%.o)
INITOBJS   = $(INITSRCS:%.cc=$(OBJDIR)/%.o)
TESTOBJS   = $(TESTSRCS:%.cc=$(OBJDIR)/%.o)
IECINFOOBJS = $(IECINFOSRCS:%.cc=$(OBJDIR)/%.o)

DEPS = $(OBJS:.o=.d) \
       $(LIBVFSOBJS:.o=.d) \
       $(DESTOBJS:.o=.d) \
       $(INITOBJS:.o=.d) \
       $(TESTOBJS:.o=.d) \
       $(IECINFOOBJS:.o=.d)

# ------------------------------------------------------------
# Build targets
# ------------------------------------------------------------

.PHONY: all test iecinfo clean cleanall

all: $(DEST)

test: $(TEST)
	./$(TEST)

# The executables are relinked when an object file or the tvision
# library changes, or when MODE/PLATFORM differ from the last link
# (the stamp below), but not on every make.

$(TEST): $(STAMP) $(TESTOBJS) $(LIBVFSOBJS)
	@echo "** linking $@..."
	$(VERBOSE)$(CXX) $(ALL_LDFLAGS) -o $@ $(TESTOBJS) $(LIBVFSOBJS) $(LDLIBS)
	@echo "## done."

# Link order as in the old makefile: DESTOBJS first, libraries after
# the objects, and INITOBJS (exithook) last, after the libraries.
# Do not reorder: static constructors/destructors and atexit handlers
# follow the link order.

$(DEST): $(STAMP) $(OBJS) $(DESTOBJS) $(LIBVFSOBJS) $(INITOBJS) $(LIBTV)
	@echo "** linking $@..."
	$(VERBOSE)$(CXX) $(ALL_LDFLAGS) -o $@ $(DESTOBJS) $(OBJS) $(LIBVFSOBJS) $(ALL_LDLIBS) $(INITOBJS)
	@echo "## done."

# iecinfo uses GRX instead of Turbo Vision. The GRX headers are needed
# only by the two files below, the other objects are shared with VC1541.

ifeq ($(PLATFORM),dos)
iecinfo: $(IECINFO)
else
iecinfo:
	@echo "iecinfo can be built only on DOS"; exit 1
endif

$(OBJDIR)/iecinfo.o $(OBJDIR)/pcx.o: PLAT_CPPFLAGS += -I$(GRXINC)

$(IECINFO): $(STAMP) $(IECINFOOBJS)
	@echo "** linking $@..."
	$(VERBOSE)$(CXX) $(ALL_LDFLAGS) -L$(GRXLIB) -o $@ $(IECINFOOBJS) -lgrx20 $(LDLIBS)
	@echo "## done."

# Only the stamp of the current MODE/PLATFORM survives: switching
# to another combination (and back) creates a new, newer stamp.

$(STAMP): | $(OBJDIR)
	$(VERBOSE)rm -f obj/.build-*
	$(VERBOSE)touch $@

# ------------------------------------------------------------
# Compilation
# ------------------------------------------------------------

$(OBJDIR):
	@echo "-- creating object directory $@..."
	$(VERBOSE)mkdir -p $@

$(OBJDIR)/%.o: %.cc | $(OBJDIR)
	@echo "++ compiling $<..."
	$(VERBOSE)$(CXX) $(ALL_CPPFLAGS) $(ALL_CXXFLAGS) -MMD -MP -c -o $@ $<

# ------------------------------------------------------------
# Include generated dependencies
# ------------------------------------------------------------

-include $(DEPS)

# ------------------------------------------------------------
# Cleaning
# ------------------------------------------------------------

clean:
	$(VERBOSE)rm -rf obj

cleanall: clean
	$(VERBOSE)rm -f $(DEST) $(IECINFO)
