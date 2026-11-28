SHELL       := /bin/sh

PERL        ?= perl
OPLIST_PL   ?= tools/oplist.pl
OPLIST_SRC  ?= options.oplist

ifneq ($(wildcard $(OPLIST_PL) $(OPLIST_SRC)),)
$(eval $(shell $(PERL) $(OPLIST_PL) --format=make --prefix=CFG_ $(OPLIST_SRC)))

endif


CURDIR      := $(abspath .)

S           ?= $(if $(CFG_S),$(CFG_S),sys)

H           ?= $(if $(CFG_H),$(CFG_H),head)
L           ?= $(if $(CFG_L),$(CFG_L),lib)
B           ?= $(if $(CFG_B),$(CFG_B),bin)
E           ?= $(if $(CFG_E),$(CFG_E),etc)
U_DIR       ?= $(if $(CFG_U_DIR),$(CFG_U_DIR),user)


ARCH         ?= $(if $(CFG_ARCH),$(CFG_ARCH),mips64eb)
MACHINE      := $(if $(CFG_MACHINE),$(CFG_MACHINE),$(if $(ARCH),$(ARCH),malta))
MACHINE_ARCH := $(if $(CFG_MACHINE_ARCH),$(CFG_MACHINE_ARCH),$(ARCH))
ARCH_DIR     := $(if $(CFG_ARCH_DIR),$(CFG_ARCH_DIR),$(if $(wildcard arch/$(ARCH)),arch/$(ARCH),arch/pmax))
KERNCONF     := $(if $(CFG_KERNCONF),$(CFG_KERNCONF),GENERIC)
DIRLIST      ?= $(if $(CFG_DIRLIST),$(CFG_DIRLIST),$(E)/dirlist)
NOTICE_SRC   ?= $(if $(CFG_NOTICE_SRC),$(CFG_NOTICE_SRC),$(CURDIR)/NOTICE.src)

U           ?= $(if $(CFG_U),$(CFG_U),0)
C           ?=
O           ?=
A           ?=


ifneq ($(strip $(O)),)
  ifneq ($(filter /% .%,$(O)),)
    OBJDIR ?= $(if $(filter 1,$(U)),$(O)$(CURDIR),$(O))
  else
    OBJDIR ?= $(if $(CFG_OBJDIR),$(CFG_OBJDIR),.)
  endif
else

  OBJDIR    ?= $(if $(CFG_OBJDIR),$(CFG_OBJDIR),.)
endif

STAGING_DIR ?= $(if $(CFG_STAGING_DIR),$(CFG_STAGING_DIR),$(OBJDIR)/stage)
DESTDIR     ?= $(if $(CFG_DESTDIR),$(CFG_DESTDIR),$(STAGING_DIR))
BOOTARGS    ?= $(if $(CFG_BOOTARGS),$(CFG_BOOTARGS),)

SHLDIR      ?= $(if $(CFG_SHLDIR),$(CFG_SHLDIR),)

SHLDIR_SUBDIR ?= $(if $(CFG_SHLDIR_SUBDIR),$(CFG_SHLDIR_SUBDIR),0)
VIRT_BACKEND := $(if $(CFG_VIRT_BACKEND),$(CFG_VIRT_BACKEND),qemu)

CCS_NAME     := $(if $(CFG_CCS),$(CFG_CCS),GNUcompile)

CCS_TAG      := $(shell printf '%s' '$(CCS_NAME)' | tr '[:lower:].-' '[:upper:]__')
CROSS_PREFIX := $(if $(strip $(CFG__PREFIX)),$(strip $(CFG__PREFIX)),mips-linux-gnu-)

_resolve_tool = $(if $(and $(1),$(filter-out _prefix%,$(1))),$(1),$(CROSS_PREFIX)$(2))

_raw_cc    := $(firstword $(if $(CFG_$(CCS_TAG)_CC),$(CFG_$(CCS_TAG)_CC),$(CFG_GNUCOMPILE_CC)))
_raw_ld    := $(firstword $(if $(CFG_$(CCS_TAG)_LD),$(CFG_$(CCS_TAG)_LD),$(CFG_GNUCOMPILE_LD)))
_raw_dump  := $(firstword $(if $(CFG_$(CCS_TAG)_OBJDUMP),$(CFG_$(CCS_TAG)_OBJDUMP),$(CFG_GNUCOMPILE_OBJDUMP)))

_raw_strip := $(firstword $(if $(CFG_$(CCS_TAG)_STRIP),$(CFG_$(CCS_TAG)_STRIP),$(CFG_GNUCOMPILE_STRIP)))
_raw_copy  := $(firstword $(if $(CFG_$(CCS_TAG)_OBJCOPY),$(CFG_$(CCS_TAG)_OBJCOPY),$(CFG_GNUCOMPILE_OBJCOPY)))

CC          := $(call _resolve_tool,$(_raw_cc),gcc)
LD          := $(call _resolve_tool,$(_raw_ld),ld)
OBJDUMP     := $(call _resolve_tool,$(_raw_dump),objdump)
STRIP       := $(call _resolve_tool,$(_raw_strip),strip)
OBJCOPY     := $(call _resolve_tool,$(_raw_copy),objcopy)
CCS_CFLAGS  := $(if $(CFG_$(CCS_TAG)_FLAGS),$(CFG_$(CCS_TAG)_FLAGS),$(CFG_GNUCOMPILE_FLAGS))
CCS_LDFLAGS := $(if $(CFG_$(CCS_TAG)_LDFLAGS),$(CFG_$(CCS_TAG)_LDFLAGS),$(CFG_GNUCOMPILE_LDFLAGS))

MIPS64_FLAGS := $(if $(filter mips64%,$(ARCH)),-mips64 -mabi=64,)
CFLAGS += $(MIPS64_FLAGS)

ifeq ($(C),OPTIMIZE)
  ifeq ($(or $(filter CC,$(O)),$(filter ,$(O))),)
    CCS_CFLAGS += $(if $(A),$(A),-O2)
  endif

else ifeq ($(C),CFLAGS)
  ifneq ($(strip $(A)),)
    CCS_CFLAGS += $(A)
  endif
else ifeq ($(C),LDFLAGS)
  ifneq ($(strip $(A)),)

    LDFLAGS += $(A)
  endif
else ifeq ($(C),CC)
  ifneq ($(strip $(A)),)
    CC := $(A)
  endif

endif


-include mk/config.mk
-include mk/toolchain.mk
-include mk/kernel.obj.mk
-include mk/user.mk


GCC_INC     := $(shell $(CC) -print-file-name=include 2>/dev/null)
BASE_WARN    = -Wno-unused-variable -Wno-unused-but-set-variable \
               -Wno-implicit-function-declaration -Wno-parentheses \
               -Wno-char-subscripts -Wno-sign-compare \
               -Wno-bool-operation -Wno-int-in-bool-context -Wno-pointer-compare

CFLAGS      := $(filter-out -Werror -pedantic -Wpedantic -Wno-unknown-attributes,$(CFLAGS)) \
               $(CCS_CFLAGS) -D__NP_NOHOST -DBSD -DSMALL $(BASE_WARN) \
               -I$(ARCH_DIR)/include -I$(ARCH_DIR) -Iarch -I. -I$(OBJDIR) \
               -nostdinc $(if $(GCC_INC),-isystem $(GCC_INC),)

CFLAGS      += $(if $(CFG_SYSNAME),-DSHW_SYSNAME=\"$(CFG_SYSNAME)\",) \
               $(if $(CFG_KERNCONF),-DSHW_KERNCONF=\"$(CFG_KERNCONF)\",)
KERN_CFLAGS  = $(CFLAGS) -D_KERNEL -DKERNEL
KERN_ASM_FLAGS := $(if $(filter rv64%,$(ARCH)),-march=rv64gc,) $(MIPS64_FLAGS)


SUB_CFLAGS   = -std=gnu99 -Wno-old-style-definition -D__NP_NOHOST -DBSD -DSMALL -MMD $(MIPS64_FLAGS) $(BASE_WARN) \
               -I$(CURDIR)/$(ARCH_DIR)/include -I$(CURDIR)/$(ARCH_DIR) -I$(CURDIR)/arch \
               -I$(CURDIR) -I$(CURDIR)/$(H) -I$(OBJDIR) -nostdinc \
               $(if $(GCC_INC),-isystem$(GCC_INC),) \
               -include $(CURDIR)/$(H)/sys/opt_config.h \
               $(if $(CFG_SYSNAME),-DSHW_SYSNAME=\"$(CFG_SYSNAME)\",) \
               $(if $(CFG_KERNCONF),-DSHW_KERNCONF=\"$(CFG_KERNCONF)\",)

SUB_ULIB     = $(addprefix $(CURDIR)/,$(ULIB))

SUB_USER_LD  = $(CURDIR)/$(USER_LD)

NP_INC_DIR      := $(OBJDIR)/..nonportable.include

MKFS_INC_DIR    := $(OBJDIR)/.mkfs_inc

NP_NOTICE_BLOCK := $(OBJDIR)/.np_notice_comment.txt
NOTICE_AWK       = BEGIN { block = ""; while ((getline line < nfile) > 0) block = block line "\n"; close(nfile); sub(/\n$$/, "", block); }

GDBPORT     ?= $(if $(CFG_GDBPORT),$(CFG_GDBPORT),$(shell expr "$$(id -u)" % 5000 + 25000))
EMUL_BIN    ?= $(if $(CFG_EMULBIN),$(CFG_EMULBIN),$(if $(QEMU),$(QEMU),qemu-system-mips64))
EMUL_MEM    ?= $(if $(CFG_EMULMEM),$(CFG_EMULMEM),128M)
CPUS        ?= $(if $(CFG_CPUS),$(CFG_CPUS),1)


.PHONY: all build clobber objdir subdirs vmunix world installworld installvmunix \
        install depend cleandir clean cleanworld cleanvmunix lint_headers disthead \
        virtualize debugvm gdbport checkvm stage_dirlist np_headers np_notice_block etc_glob shell_prog

all: objdir np_headers vmunix world fs.img
build: all
clobber: cleandir


objdir:
	@if [ "$(OBJDIR)" != "." ]; then \
		mkdir -p "$(OBJDIR)/$(S)/conf" "$(OBJDIR)/$(ARCH_DIR)" "$(OBJDIR)/$(H)/sys" \
		         "$(OBJDIR)/$(L)" "$(OBJDIR)/$(B)" "$(OBJDIR)/$(E)" "$(OBJDIR)/mkfs"; \
	else \
		mkdir -p "$(S)/conf" "$(H)/sys" "$(E)"; \
	fi


np_notice_block: objdir
	@if [ -f "$(NOTICE_SRC)" ]; then \
		awk 'BEGIN { print "/*" } { print " * " $$0 } END { print " */" }' "$(NOTICE_SRC)" > "$(NP_NOTICE_BLOCK)"; \
	else \
		printf '/*\n * Copyright (c) project contributors. All rights reserved.\n */\n' > "$(NP_NOTICE_BLOCK)"; \
	fi

np_headers: np_notice_block
	@set -e; \
	rm -rf "$(NP_INC_DIR)" "$(MKFS_INC_DIR)"; \
	mkdir -p "$(NP_INC_DIR)" "$(MKFS_INC_DIR)/sys"; \
	if [ -d "$(H)" ]; then \
		find "$(H)" -type f -name '*.h' | while IFS= read -r hdr; do \
			rel="$${hdr#$(H)/}"; \
			mkdir -p "$(NP_INC_DIR)/$$(dirname "$$rel")"; \
			awk -v nfile="$(NP_NOTICE_BLOCK)" ' \
				BEGIN { \
					block = ""; \
					while ((getline line < nfile) > 0) block = block line "\n"; \
					close(nfile); \
					sub(/\n$$/, "", block); \
				} \
				{ \
					gsub(/\/\*-[[:space:]]*(copyrights|notice|license)[[:space:]]*;[[:space:]]*\*\//, block); \
					sub(/^[[:space:]]*#[[:space:]]*incl__np[[:space:]]*<([^>]+)>/, "#include_next <\\1>"); \
					sub(/^[[:space:]]*#[[:space:]]*incl__np[[:space:]]*"([^"]+)"/, "#include_next \"\\1\""); \
					gsub(/#[[:space:]]*include__np\b/, "#include_next"); \
					sub(/^[[:space:]]*#[[:space:]]*incl[[:space:]]*<([^>]+)>/, "#include <\\1>"); \
					sub(/^[[:space:]]*#[[:space:]]*incl[[:space:]]*"([^"]+)"/, "#include \"\\1\""); \
					print; \
				}' "$$hdr" > "$(NP_INC_DIR)/$$rel"; \
		done; \
	fi; \
	for sh in fs.h param.h spinlock.h sleeplock.h; do \
		if [ -f "$(NP_INC_DIR)/sys/$$sh" ]; then \
			cp -p "$(NP_INC_DIR)/sys/$$sh" "$(MKFS_INC_DIR)/sys/$$sh"; \
		fi; \
	done

disthead: np_notice_block

	@set -e; echo "==> Expanding header placeholders from $(NOTICE_SRC)"; \
	find "$(S)" "$(H)" "$(L)" "$(B)" mkfs -type f \( -name '*.c' -o -name '*.h' -o -name '*.S' -o -name '*.s' \) 2>/dev/null | \
	while IFS= read -r src; do \
		awk -v nfile="$(NP_NOTICE_BLOCK)" '$(NOTICE_AWK) { gsub(/\/\*-[[:space:]]*(copyrights|notice|license|devel|todo-hdr)[[:space:]]*;[[:space:]]*\*\//, block); print; }' "$$src" > "$$src.tmp" && mv "$$src.tmp" "$$src"; \
	done; $(MAKE) lint_headers

lint_headers:
	@set -e; bad=0; \
	for f in $$(find "$(S)" "$(H)" "$(L)" "$(B)" mkfs -type f \( -name '*.c' -o -name '*.h' -o -name '*.S' -o -name '*.s' \) 2>/dev/null); do \
		grep -nE '/\*-[[:space:]]*(copyrights|notice|license|devel|todo-hdr)[[:space:]]*;[[:space:]]*\*/' "$$f" >/dev/null 2>&1 && { echo "lint: unexpanded placeholder in $$f" >&2; bad=1; }; \
		case "$$f" in "$(H)"/*.h|"${H}"/sys/*.h) grep -qE "^#ifndef[[:space:]]+_?[A-Z0-9_]+_H_?" "$$f" || { echo "lint: missing include guard in $$f" >&2; bad=1; };; esac; \
	done; exit $$bad

subdirs: objdir np_headers ulib

	@set -e; for base in $(L) $(B); do \
		[ -d "$$base" ] || continue; \
		for d in "$$base"/*; do \
			[ -d "$$d" ] && [ -f "$$d/Makefile" ] || continue; \
			echo "==> $$d"; \
			$(MAKE) -C "$$d" TOP="$(CURDIR)" CC="$(CC)" LD="$(LD)" OBJDUMP="$(OBJDUMP)" \
			        CFLAGS="$(SUB_CFLAGS)" LDFLAGS="$(LDFLAGS)" ULIB="$(SUB_ULIB)" \
			        USER_LD="$(SUB_USER_LD)" DESTDIR="$(DESTDIR)" install; \
		done; \
	done


etc_glob: objdir np_headers ulib
	@if [ -f "$(E)/glob.c" ]; then \
		echo "==> $(E)/glob"; \
		$(CC) $(CFLAGS) -o $(OBJDIR)/$(E)/glob.o -c $(E)/glob.c; \
		$(LD) $(LDFLAGS) -T $(USER_LD) -o $(OBJDIR)/$(E)/glob $(OBJDIR)/$(E)/glob.o $(ULIB); \
	fi

shell_prog: objdir np_headers ulib
	@set -e; if [ -n "$(SHLDIR)" ]; then \
		sh_rel=$$(printf '%s\n' "$(SHLDIR)" | sed 's|^//*||'); \
		case "$$sh_rel" in \
		*.c) \
			[ -f "$(CURDIR)/$$sh_rel" ] && { \
				mkdir -p "$(dir $(OBJDIR)/$${sh_rel%.c})"; \
				$(CC) $(CFLAGS) -o "$(OBJDIR)/$${sh_rel%.c}.o" -c "$(CURDIR)/$$sh_rel"; \
				$(LD) $(LDFLAGS) -T $(USER_LD) -o "$(OBJDIR)/$${sh_rel%.c}" "$(OBJDIR)/$${sh_rel%.c}.o" $(ULIB); \
			} ;; \
		*/Makefile) \
			sh_dir="$(CURDIR)/$$(dirname "$$sh_rel")"; \
			[ -d "$$sh_dir" ] && $(MAKE) -C "$$sh_dir" TOP="$(CURDIR)" SHELL="$(SHELL)" CC="$(CC)" LD="$(LD)" OBJDUMP="$(OBJDUMP)" CFLAGS="$(SUB_CFLAGS)" LDFLAGS="$(LDFLAGS)" ULIB="$(SUB_ULIB)" USER_LD="$(SUB_USER_LD)" DESTDIR="$(STAGING_DIR)" install ;; \
		*) \
			if [ "$(SHLDIR_SUBDIR)" = "1" ] && [ -d "$(CURDIR)/$$sh_rel" ] && [ -f "$(CURDIR)/$$sh_rel/Makefile" ]; then \
				$(MAKE) -C "$(CURDIR)/$$sh_rel" TOP="$(CURDIR)" SHELL="$(SHELL)" CC="$(CC)" LD="$(LD)" OBJDUMP="$(OBJDUMP)" CFLAGS="$(SUB_CFLAGS)" LDFLAGS="$(LDFLAGS)" ULIB="$(SUB_ULIB)" USER_LD="$(SUB_USER_LD)" DESTDIR="$(STAGING_DIR)" install; \
			fi ;; \
		esac; \
	fi

vmunix: objdir np_headers $(S)/vmunix

world: objdir np_headers subdirs $(UPROGS) etc_glob shell_prog mkfs/newfs

installvmunix: vmunix
	@mkdir -p "$(DESTDIR)/boot/kernel"

	cp -p $(S)/vmunix "$(DESTDIR)/boot/kernel/vmunix"
	@[ -f $(S)/vmunix.sym ] && cp -p $(S)/vmunix.sym "$(DESTDIR)/boot/kernel/vmunix.sym" || true

installworld: world stage_dirlist
	@set -e; mkdir -p "$(DESTDIR)/bin" "$(DESTDIR)/etc" "$(DESTDIR)/usr"; \
	for sub in bin etc; do \
		[ -d "$(STAGING_DIR)/$$sub" ] || continue; \

		for f in "$(STAGING_DIR)/$$sub"/*; do \
			[ -f "$$f" ] || continue; \
			case "$$f" in *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) continue ;; esac; \
			cp -p "$$f" "$(DESTDIR)/$$sub/"; \
		done; \
	done; \
	if [ -d "$(STAGING_DIR)/usr" ]; then \
		find "$(STAGING_DIR)/usr" -type f ! -name '*.c' ! -name '*.h' ! -name '*.S' ! -name '*.s' ! -name '*.o' ! -name '*.d' ! -name '*.asm' ! -name '*.sym' ! -name '*.mk' ! -name '*.bak' ! -name '*~' | \
		while IFS= read -r f; do rel="$${f#$(STAGING_DIR)/}"; mkdir -p "$(DESTDIR)/$$(dirname "$$rel")"; cp -p "$$f" "$(DESTDIR)/$$rel"; done; \
	fi

install: installvmunix installworld


depend: objdir np_headers
	@for f in $(basename $(KERN_C_OBJS)) $(basename $(UPROGS)); do \

		[ -f "$$f.c" ] && $(CC) $(KERN_CFLAGS) -MM -MT "$$f.o" -MF "$$f.d" "$$f.c" || true; \
	done

$(filter-out sys/_stack_chk.o,$(KERN_C_OBJS)): %.o: %.c
	@mkdir -p $(dir $@)

	$(CC) $(KERN_CFLAGS) -c -o $@ $<

$(filter-out $(ARCH_DIR)/helpr.o,$(KERN_ASM)): %.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(KERN_ASM_FLAGS) -g $(DETFLAGS) -D_KERNEL -DKERNEL -include $(H)/sys/opt_config.h -I$(H) -I$(ARCH_DIR)/include -I$(ARCH_DIR) -Iarch -I. -c -o $@ $<

$(H)/sys/ver.h: $(S)/conf/newvers.sh
	@mkdir -p $(dir $@) sys
	sh $(S)/conf/newvers.sh -m $(MACHINE) -i $(KERNCONF) $(if $(OSRELEASE),-r "$(OSRELEASE)",)
	@: > $@

vers.c: objdir $(S)/conf/newvers.sh
	@mkdir -p "$(OBJDIR)" "$(H)/sys"
	sh $(S)/conf/newvers.sh -m $(MACHINE) -i $(KERNCONF) $(if $(OSRELEASE),-r "$(OSRELEASE)",)
	@[ "$(OBJDIR)" != "." ] && [ -f vers.c ] && mv vers.c "$(OBJDIR)/vers.c" || true


vers.o: objdir vers.c
	@mkdir -p $(dir $@)
	$(CC) $(KERN_CFLAGS) -c -o $@ vers.c

$(S)/vmunix: $(KERN_OBJS) $(ARCH_DIR)/kernel.ld
	$(LD) $(LDFLAGS) -T $(ARCH_DIR)/kernel.ld -o $@ $(filter-out $(ARCH_DIR)/kernel.ld,$(KERN_OBJS))
	$(OBJDUMP) -S $@ > $(S)/vmunix.asm
	$(OBJDUMP) -t $@ | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $(S)/vmunix.sym

mkfs/newfs: np_headers mkfs/mkfs.c $(H)/sys/fs.h $(H)/sys/param.h
	@mkdir -p $(dir $@)
	$(if $(filter 1,$(SHADOW_HOSTONLY_mkfs)),$(HOSTCC),$(CC)) -I$(MKFS_INC_DIR) -o $@ mkfs/mkfs.c

stage_dirlist: stage_user vmunix etc_glob shell_prog
	@set -e; rm -rf "$(STAGING_DIR)"; mkdir -p "$(STAGING_DIR)/bin" "$(STAGING_DIR)/etc"; \
	if [ -f "$(DIRLIST)" ]; then \
		while IFS= read -r line || [ -n "$$line" ]; do \
			clean=$$(printf '%s\n' "$$line" | sed 's/#.*//; s/^[[:space:]]*//; s/[[:space:]]*$$//'); \
			[ -n "$$clean" ] || continue; \
			dst=$$(printf '%s\n' "$$clean" | awk '{print $$1}'); \
			src=$$(printf '%s\n' "$$clean" | awk '{print $$2}'); \
			[ -n "$$dst" ] && [ -n "$$src" ] || continue; \
			dst_rel=$$(printf '%s\n' "$$dst" | sed 's|^//*||'); \
			src_rel=$$(printf '%s\n' "$$src" | sed 's|^//*||'); \
			src_path="$(CURDIR)/$$src_rel"; dst_path="$(STAGING_DIR)/$$dst_rel"; \
			mkdir -p "$$dst_path"; \
			if [ -d "$$src_path" ]; then \
				for f in "$$src_path"/*; do \
					[ -f "$$f" ] || continue; base=$$(basename "$$f"); \
					case "$$base" in *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) continue ;; esac; \
					[ "$$src_rel" = "bin" ] && [ -f "$(STAGING_BIN_DIR)/$$base" ] && cp "$(STAGING_BIN_DIR)/$$base" "$$dst_path/$$base" || cp "$$f" "$$dst_path/$$base"; \
				done; \
			elif [ -f "$$src_path" ]; then \
				case "$$(basename "$$src_path")" in *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) ;; *) cp "$$src_path" "$$dst_path/" ;; esac; \
			fi; \
		done < "$(DIRLIST)"; \
	fi; \
	for pair in "$(STAGING_BIN_DIR):bin" "$(STAGING_ETC_DIR):etc"; do \
		sdir="$${pair%%:*}"; ssub="$${pair##*:}"; \
		[ -d "$$sdir" ] || continue; mkdir -p "$(STAGING_DIR)/$$ssub"; \
		for f in "$$sdir"/*; do \
			[ -f "$$f" ] || continue; \
			case "$$(basename "$$f")" in *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) continue ;; esac; \
			cp "$$f" "$(STAGING_DIR)/$$ssub/"; \
		done; \
	done; \
	for base in $(L) $(B); do \
		[ -d "$$base" ] || continue; \
		for d in "$$base"/*; do \
			[ -d "$$d" ] || continue; subname=$$(basename "$$d"); \
			if [ -d "$$d/stage" ]; then \
				find "$$d/stage" -type f ! -name '*.c' ! -name '*.h' ! -name '*.S' ! -name '*.s' ! -name '*.o' ! -name '*.d' ! -name '*.asm' ! -name '*.sym' ! -name '*.mk' ! -name '*.bak' ! -name '*~' | \
				while IFS= read -r sf; do srel="$${sf#$$d/stage/}"; mkdir -p "$(STAGING_DIR)/$$(dirname "$$srel")"; cp -p "$$sf" "$(STAGING_DIR)/$$srel"; done; \
			fi; \
			if [ "$$base" = "$(B)" ]; then \
				[ -f "$$d/$$subname" ] && cp -p "$$d/$$subname" "$(STAGING_DIR)/bin/$$subname" || ([ -f "$$d/_$$subname" ] && cp -p "$$d/_$$subname" "$(STAGING_DIR)/bin/$$subname"); \
			fi; \
		done; \
	done; \
	if [ -n "$(SHLDIR)" ]; then \
		sh_rel=$$(printf '%s\n' "$(SHLDIR)" | sed 's|^//*||'); \
		sh_dst_name=$$(basename "$${SHELL:-/bin/sh}"); \
		case "$$sh_rel" in \
		*.c) [ -f "$(OBJDIR)/$${sh_rel%.c}" ] && { mkdir -p "$(STAGING_DIR)/bin"; cp -p "$(OBJDIR)/$${sh_rel%.c}" "$(STAGING_DIR)/bin/$$sh_dst_name"; } ;; \
		*/Makefile) sh_dir="$(CURDIR)/$$(dirname "$$sh_rel")"; for cand in "$$sh_dir/$$sh_dst_name" "$$sh_dir/sh" "$$sh_dir/stage/bin/$$sh_dst_name" "$$sh_dir/stage/bin/sh"; do [ -f "$$cand" ] && { mkdir -p "$(STAGING_DIR)/bin"; cp -p "$$cand" "$(STAGING_DIR)/bin/$$sh_dst_name"; break; } || true; done ;; \
		*) [ -d "$(CURDIR)/$$sh_rel" ] && for cand in "$(CURDIR)/$$sh_rel/$$sh_dst_name" "$(CURDIR)/$$sh_rel/sh" "$(CURDIR)/$$sh_rel/stage/bin/$$sh_dst_name" "$(CURDIR)/$$sh_rel/stage/bin/sh"; do [ -f "$$cand" ] && { mkdir -p "$(STAGING_DIR)/bin"; cp -p "$$cand" "$(STAGING_DIR)/bin/$$sh_dst_name"; break; } || true; done ;; \
		esac; \
	fi; \
	[ -f "$(OBJDIR)/$(E)/glob" ] && { mkdir -p "$(STAGING_DIR)/etc"; cp -p "$(OBJDIR)/$(E)/glob" "$(STAGING_DIR)/etc/glob"; } || true; \
	[ -f "$(S)/vmunix" ] && cp -p "$(S)/vmunix" "$(STAGING_DIR)/vmunix" || true

$(S)/ver.h: $(H)/sys/ver.h
	@mkdir -p $(dir $@)
	cp -p $(H)/sys/ver.h $@

fs.img: mkfs/newfs COPYING stage_dirlist
	@set -e; bytes=$$(wc -c < COPYING); \
	if [ -d "$(STAGING_DIR)" ]; then \
		for f in $$(find "$(STAGING_DIR)" -type f); do bytes=$$((bytes + $$(wc -c < "$$f"))); done; \
	fi; \
	data_blks=$$(((bytes + 1023) / 1024)); ind_blks=$$((data_blks / 64 + 64)); total_blks=$$((data_blks + ind_blks + 1536)); \
	[ "$$total_blks" -lt 32768 ] && total_blks=32768; \
	inodes=$$((total_blks / 4)); [ "$$inodes" -lt 2048 ] && inodes=2048; [ "$$inodes" -gt 8192 ] && inodes=8192; \
	extra_args=""; \
	for d in bin etc usr; do [ -d "$(STAGING_DIR)/$$d" ] && extra_args="$$extra_args -$${d:0:1} $(STAGING_DIR)/$$d"; done; \
	mkfs/newfs -n "$$inodes" -s "$$total_blks" $$extra_args fs.img COPYING

-include $(addsuffix .d,$(basename $(KERN_OBJS) $(UPROGS)))

QEMUOPTS = -machine $(MACHINE) -kernel $(S)/vmunix -m $(EMUL_MEM) -smp $(CPUS) -nographic \
           -drive file=fs.img,if=none,format=raw,id=x0 \
           -device virtio-blk-device,drive=x0 \

           $(if $(BOOTARGS),-append "$(BOOTARGS)",)
QEMUGDB := $(shell if $(EMUL_BIN) -help 2>/dev/null | grep -q -- "-gdb"; then echo "-gdb tcp::$(GDBPORT)"; else echo "-s -p $(GDBPORT)"; fi)

.gdbinit: .gdbinit.tmpl-riscv

	sed "s/:1234/:$(GDBPORT)/" < $< > $@

checkvm:
	@command -v "$(EMUL_BIN)" >/dev/null 2>&1 || { echo "ERROR: '$(EMUL_BIN)' not found" >&2; exit 1; }; \
	if [ -n "$(MIN_QEMU_VERSION)" ]; then \
		ver=$$("$(EMUL_BIN)" --version | head -n 1 | sed -E "s/^QEMU emulator version ([0-9]+\.[0-9]+)\..*/\1/"); \
		[ "$$(echo "$$ver >= $(MIN_QEMU_VERSION)" | bc)" -eq 0 ] && { echo "ERROR: Need qemu >= $(MIN_QEMU_VERSION)" >&2; exit 1; } || true; \
	fi

virtualize: checkvm all
	"$(EMUL_BIN)" $(QEMUOPTS)

debugvm: checkvm vmunix fs.img .gdbinit
	@echo "*** Run 'gdb' in another window." >&2
	"$(EMUL_BIN)" $(QEMUOPTS) -S $(QEMUGDB)

$(OPT_HDR) $(GEN_MK): $(CONFIG_FILE) $(CFG_AWK)
	@if [ -n "$(CONFIG_FILE)" ] && [ -f "$(CONFIG_FILE)" ] && [ -f "$(CFG_AWK)" ]; then \
		mkdir -p mk "$(dir $(OPT_HDR))"; \
		awk -v gen_mk="$(GEN_MK).tmp" -f "$(CFG_AWK)" "$(CONFIG_FILE)" > "$(OPT_HDR).tmp"; \
		mv "$(GEN_MK).tmp" "$(GEN_MK)"; \
		mv "$(OPT_HDR).tmp" "$(OPT_HDR)"; \
	fi

gdbport:
	@echo $(GDBPORT)

cleanvmunix:
	rm -f $(S)/*.o $(S)/*.d $(S)/*.asm $(S)/*.sym $(S)/vmunix $(S)/vmunix.elf $(S)/vmunix.stripped \
	      $(ARCH_DIR)/*.o $(ARCH_DIR)/*.d vers.c vers.o version .version $(H)/sys/ver.h $(H)/sys/opt_config.h

cleanworld:
	@set -e; for base in $(L) $(B); do \
		[ -d "$$base" ] || continue; \
		for d in "$$base"/*; do [ -d "$$d" ] && [ -f "$$d/Makefile" ] && $(MAKE) -C "$$d" clean || true; done; \
	done
	rm -f $(L)/*.o $(L)/*.d $(L)/usys.S $(B)/*.o $(B)/*.d $(E)/glob.o $(E)/glob \
	      mkfs/*.o mkfs/*.d mkfs/newfs fs.img $(UPROGS) $(GEN_MK) $(SHADOW_GEN)
	rm -rf "$(STAGING_DIR)" "$(NP_INC_DIR)" "$(MKFS_INC_DIR)" "$(NP_NOTICE_BLOCK)"


clean: cleanvmunix cleanworld
	rm -f *.tex *.dvi *.idx *.aux *.log *.ind *.ilg .gdbinit

cleandir: clean
