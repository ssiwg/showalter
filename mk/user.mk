# Userland objects, staging, and programs driven by mk/user.oplist + tools/oplist.pl
PERL            ?= perl
OPLIST_PL       ?= tools/oplist.pl
MK_USER_OPLIST  ?= mk/user.oplist

ifneq ($(wildcard $(OPLIST_PL) $(MK_USER_OPLIST)),)
$(eval $(shell $(PERL) $(OPLIST_PL) --format=make --prefix=MUSER_ $(MK_USER_OPLIST)))
endif

LIB_DIR         ?= $(if $(MUSER_LIB_DIR),$(MUSER_LIB_DIR),lib)
BIN_DIR         ?= $(if $(MUSER_BIN_DIR),$(MUSER_BIN_DIR),bin)
HEAD_DIR        ?= $(if $(MUSER_HEAD_DIR),$(MUSER_HEAD_DIR),head)
ETC_DIR         ?= $(if $(MUSER_ETC_DIR),$(MUSER_ETC_DIR),etc)

ARCH_DIR        ?= arch/$(MACHINE)

OBJDIR          ?= .
STAGING_BIN_DIR ?= $(OBJDIR)/bin
STAGING_ETC_DIR ?= $(OBJDIR)/etc

_ARCH_HELPR_OBJ := $(if $(wildcard $(ARCH_DIR)/helpr.S),$(ARCH_DIR)/helpr.o,)

_BASE_ULIB      := $(addprefix $(LIB_DIR)/,libc.o usys.o malloc.o getopt.o stdlib.o fnmatch.o environ.o isatty.o string.o crypt.o passwd.o dir.o stdio.o access.o ctype.o errno.o glob.o resource.o signal.o time.o times.o strsignal.o vis.o wait.o getwd.o wctype.o wchar.o setmode.o strtoimax.o strspn.o strcoll.o procname.o locale.o sysconf.o fcntl.o) \
                   $(_ARCH_HELPR_OBJ) $(ARCH_DIR)/setjmp.o $(S)/_stack_chk.o


ULIB            := $(_BASE_ULIB) $(if $(strip $(EXTRA_ULIB)),$(EXTRA_ULIB),)
USER_LD         ?= $(ARCH_DIR)/$(if $(MUSER_USER_LD_NAME),$(MUSER_USER_LD_NAME),user.ld)

_FALLBACK_PROGS := $(addprefix $(BIN_DIR)/,$(MUSER_FALLBACK_PROGS))
_LIB_SRCS       := $(if $(MUSER_LIB_SRCS),$(MUSER_LIB_SRCS),ulib.c printf.c umalloc.c)
_SKIP_PROGS     := $(if $(MUSER_SKIP_PROGS),$(MUSER_SKIP_PROGS),usertests.c stressfs.c forktest.c logstress.c zombie.c forphan.c dorphan.c)

_BIN_C_SRCS     := $(wildcard $(BIN_DIR)/*.c)
_SKIP_C_SRCS    := $(addprefix $(BIN_DIR)/,$(_LIB_SRCS) $(_SKIP_PROGS))
_PROG_C_SRCS    := $(filter-out $(_SKIP_C_SRCS),$(_BIN_C_SRCS))
_AUTO_PROGS     := $(addprefix $(BIN_DIR)/_,$(notdir $(basename $(_PROG_C_SRCS))))

_DETECTED_PROGS := $(if $(strip $(_AUTO_PROGS)),$(_AUTO_PROGS),$(_FALLBACK_PROGS))
UPROGS          := $(_DETECTED_PROGS) $(if $(strip $(EXTRA_UPROGS)),$(EXTRA_UPROGS),)

_STAGED_BINS    := $(patsubst $(BIN_DIR)/_%,$(STAGING_BIN_DIR)/%,$(UPROGS))
_ETC_FILES      := $(wildcard $(ETC_DIR)/*)
_STAGED_ETC     := $(patsubst $(ETC_DIR)/%,$(STAGING_ETC_DIR)/%,$(_ETC_FILES))

.PHONY: ulib stage_user

ulib: $(ULIB)
stage_user: $(_STAGED_BINS) $(_STAGED_ETC)

$(LIB_DIR)/usys.S: $(LIB_DIR)/sys.pl $(LIB_DIR)/depvax_sys.pl $(LIB_DIR)/deprv64gc_sys.pl
	@if [ -f "$(LIB_DIR)/sys.pl" ]; then \
		ARCH="$(ARCH)" MACHINE="$(MACHINE)" $(PERL) "$(LIB_DIR)/sys.pl" > "$@"; \
	elif [ ! -f "$@" ]; then \
		echo "error: $(LIB_DIR)/sys.pl missing" 1>&2; exit 1; \
	fi


$(LIB_DIR)/usys.o: $(LIB_DIR)/usys.S
	$(CC) $(CFLAGS) -c -o $@ $<

$(ARCH_DIR)/helpr.o: $(ARCH_DIR)/helpr.S head/sys/opt_config.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(ARCH_DIR)/setjmp.o: $(ARCH_DIR)/setjmp.S
	$(CC) $(CFLAGS) -c -o $@ $<

$(filter-out $(LIB_DIR)/usys.o $(ARCH_DIR)/helpr.o $(ARCH_DIR)/setjmp.o $(S)/_stack_chk.o,$(ULIB)): %.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(BIN_DIR)/forktest.o: $(BIN_DIR)/forktest.c
	$(CC) $(CFLAGS) -c -o $@ $<


ifneq ($(filter $(BIN_DIR)/_forktest,$(UPROGS)),)
$(BIN_DIR)/_forktest: $(BIN_DIR)/forktest.o $(ULIB)

	$(LD) $(LDFLAGS) -N -e main -Ttext 0 -o $@ $(BIN_DIR)/forktest.o $(LIB_DIR)/ulib.o $(LIB_DIR)/usys.o
	$(OBJDUMP) -S $@ > $(BIN_DIR)/forktest.asm
	$(OBJDUMP) -t $@ | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $(BIN_DIR)/forktest.sym
endif

$(BIN_DIR)/_%.o: $(BIN_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(filter-out $(BIN_DIR)/_forktest,$(UPROGS)): $(BIN_DIR)/%: $(BIN_DIR)/%.o $(ULIB) $(USER_LD)
	$(LD) $(LDFLAGS) -T $(USER_LD) -o $@ $(BIN_DIR)/$*.o $(ULIB)
	$(OBJDUMP) -S $@ > $(BIN_DIR)/$*.asm
	$(OBJDUMP) -t $@ | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $(BIN_DIR)/$*.sym

$(STAGING_BIN_DIR)/%: $(BIN_DIR)/_%
	@mkdir -p $(STAGING_BIN_DIR)
	cp $< $@

$(STAGING_ETC_DIR)/%: $(ETC_DIR)/%
	@mkdir -p $(STAGING_ETC_DIR)
	cp $< $@
