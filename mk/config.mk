PERL             ?= perl

OPLIST_PL        ?= tools/oplist.pl

MK_CFG_OPLIST    ?= mk/config.oplist


ifneq ($(wildcard $(OPLIST_PL) $(MK_CFG_OPLIST)),)
$(eval $(shell $(PERL) $(OPLIST_PL) --format=make --prefix=MCFG_ $(MK_CFG_OPLIST)))
endif

S                ?= $(if $(CFG_S),$(CFG_S),$(if $(MCFG_S),$(MCFG_S),sys))
H                ?= $(if $(CFG_H),$(CFG_H),$(if $(MCFG_H),$(MCFG_H),head))
L                ?= $(if $(CFG_L),$(CFG_L),$(if $(MCFG_L),$(MCFG_L),lib))

B                ?= $(if $(CFG_B),$(CFG_B),$(if $(MCFG_B),$(MCFG_B),bin))
E                ?= $(if $(CFG_E),$(CFG_E),$(if $(MCFG_E),$(MCFG_E),etc))
U_DIR            ?= $(if $(CFG_U_DIR),$(CFG_U_DIR),$(if $(MCFG_U_DIR),$(MCFG_U_DIR),user))

CONFIG_FILE      ?= $(if $(CFG_CONFIG_FILE),$(CFG_CONFIG_FILE),$(MCFG_CONFIG_FILE))
GEN_MK           ?= $(if $(MCFG_GEN_MK),$(MCFG_GEN_MK),mk/config.gen.mk)
OPT_HDR          ?= $(if $(MCFG_OPT_HDR),$(MCFG_OPT_HDR),$(H)/sys/opt_config.h)
VER_HDR          ?= $(if $(MCFG_VER_HDR),$(MCFG_VER_HDR),$(H)/sys/ver.h)
VER_SCRIPT       ?= $(if $(MCFG_VER_SCRIPT),$(MCFG_VER_SCRIPT),$(S)/conf/newvers.sh)
CFG_AWK          ?= $(if $(CFG_CFG_AWK),$(CFG_CFG_AWK),mk/genconfig.awk)

SHADOW_LST       ?= $(if $(CFG_SHADOW_LST),$(CFG_SHADOW_LST),$(MCFG_SHADOW_LST))
SHADOW_GEN       ?= $(if $(CFG_SHADOW_GEN),$(CFG_SHADOW_GEN),mk/shadow.gen.mk)
SHADOW_AWK       ?= $(if $(CFG_SHADOW_AWK),$(CFG_SHADOW_AWK),mk/parse_shadow.awk)

ARCH             ?= $(if $(CFG_ARCH),$(CFG_ARCH),$(if $(MCFG_ARCH),$(MCFG_ARCH),mips64eb))
MACHINE          := $(if $(CFG_MACHINE),$(CFG_MACHINE),$(if $(MCFG_MACHINE),$(MCFG_MACHINE),malta))
MACHINE_ARCH     := $(if $(CFG_MACHINE_ARCH),$(CFG_MACHINE_ARCH),$(ARCH))
ARCH_DIR         := $(if $(CFG_ARCH_DIR),$(CFG_ARCH_DIR),$(if $(MCFG_ARCH_DIR),$(MCFG_ARCH_DIR),$(if $(wildcard arch/$(ARCH)),arch/$(ARCH),arch/pmax)))

ifneq ($(strip $(IDENT)),)
  KERNCONF := $(IDENT)
else
  KERNCONF := $(if $(CFG_KERNCONF),$(CFG_KERNCONF),$(if $(MCFG_KERNCONF),$(MCFG_KERNCONF),GENERIC))
endif

ifneq ($(strip $(CFG_SYSNAME)),)

  SHW_SYSNAME := $(CFG_SYSNAME)
endif
ifneq ($(strip $(CFG_DEVICES)),)
  SHW_DEVICES := $(CFG_DEVICES)
endif

VIRT_BACKEND     := $(if $(CFG_VIRT_BACKEND),$(CFG_VIRT_BACKEND),$(if $(MCFG_VIRT_BACKEND),$(MCFG_VIRT_BACKEND),qemu))

U                ?= $(if $(CFG_U),$(CFG_U),$(if $(MCFG_U),$(MCFG_U),0))
CURDIR           := $(abspath .)

ifneq ($(strip $(O)),)
  ifneq ($(filter /% .%,$(O)),)
    OBJDIR := $(if $(filter 1,$(U)),$(O)$(CURDIR),$(O))
  else
    OBJDIR := $(if $(CFG_OBJDIR),$(CFG_OBJDIR),.)
  endif

else
  OBJDIR         := $(if $(CFG_OBJDIR),$(CFG_OBJDIR),.)
endif


STAGING_DIR      ?= $(if $(CFG_STAGING_DIR),$(CFG_STAGING_DIR),$(OBJDIR)/stage)
DESTDIR          ?= $(if $(CFG_DESTDIR),$(CFG_DESTDIR),$(STAGING_DIR))
BOOTARGS         ?= $(if $(CFG_BOOTARGS),$(CFG_BOOTARGS),)
SHELL            := $(if $(CFG_SHELL),$(CFG_SHELL),$(if $(MCFG_SHELL),$(MCFG_SHELL),/bin/sh))
SHLDIR           ?= $(if $(CFG_SHLDIR),$(CFG_SHLDIR),$(MCFG_SHLDIR))
SHLDIR_SUBDIR    ?= $(if $(CFG_SHLDIR_SUBDIR),$(CFG_SHLDIR_SUBDIR),$(if $(MCFG_SHLDIR_SUBDIR),$(MCFG_SHLDIR_SUBDIR),0))
VAX_MEM_MB       ?= $(if $(CFG_VAX_MEM_MB),$(CFG_VAX_MEM_MB),$(if $(MCFG_VAX_MEM_MB),$(MCFG_VAX_MEM_MB),128))
CPUS             ?= $(if $(CFG_CPUS),$(CFG_CPUS),$(if $(MCFG_CPUS),$(MCFG_CPUS),1))

MIN_QEMU_VERSION ?= $(if $(CFG_MIN_QEMU_VERSION),$(CFG_MIN_QEMU_VERSION),$(MCFG_MIN_QEMU_VERSION))

ifneq ($(strip $(CONFIG_FILE)),)

ifneq ($(wildcard $(CONFIG_FILE)),)
ifneq ($(wildcard $(CFG_AWK)),)
_CFG_SYNC := $(shell mkdir -p mk "$(dir $(OPT_HDR))" && \
  if [ ! -f "$(GEN_MK)" ] || [ ! -f "$(OPT_HDR)" ] || [ "$(CONFIG_FILE)" -nt "$(GEN_MK)" ] || [ "$(CFG_AWK)" -nt "$(GEN_MK)" ] || [ "$(CONFIG_FILE)" -nt "$(OPT_HDR)" ]; then \
    awk -v gen_mk="$(GEN_MK).tmp" -f "$(CFG_AWK)" "$(CONFIG_FILE)" > "$(OPT_HDR).tmp" && \

    mv "$(GEN_MK).tmp" "$(GEN_MK)" && \
    mv "$(OPT_HDR).tmp" "$(OPT_HDR)"; \
  fi && echo ok)

$(OPT_HDR) $(GEN_MK): $(CONFIG_FILE) $(CFG_AWK)
	@mkdir -p mk "$(dir $(OPT_HDR))"
	@awk -v gen_mk="$(GEN_MK).tmp" -f "$(CFG_AWK)" "$(CONFIG_FILE)" > "$(OPT_HDR).tmp"
	@mv "$(GEN_MK).tmp" "$(GEN_MK)"
	@mv "$(OPT_HDR).tmp" "$(OPT_HDR)"
endif
endif
endif

-include $(GEN_MK)

ifneq ($(wildcard $(SHADOW_LST)),)
  ifneq ($(wildcard $(SHADOW_AWK)),)
_SHADOW_SYNC := $(shell mkdir -p mk && \
  if [ ! -f "$(SHADOW_GEN)" ] || [ "$(SHADOW_LST)" -nt "$(SHADOW_GEN)" ] || [ "$(SHADOW_AWK)" -nt "$(SHADOW_GEN)" ]; then \
    awk -f "$(SHADOW_AWK)" "$(SHADOW_LST)" > "$(SHADOW_GEN).tmp" && \
    mv "$(SHADOW_GEN).tmp" "$(SHADOW_GEN)"; \
  fi && echo ok)
  endif
endif

-include $(SHADOW_GEN)


_VER_MACH  := $(if $(strip $(MACHINE)),$(MACHINE),$(if $(MCFG_DEFAULT_MACHINE),$(MCFG_DEFAULT_MACHINE),malta))
_VER_IDENT := $(if $(strip $(KERNCONF)),$(KERNCONF),GENERIC)

ifeq ($(wildcard $(VER_HDR)),)
  ifneq ($(wildcard $(VER_SCRIPT)),)
_VER_INIT := $(shell mkdir -p "$(S)" "$(dir $(VER_HDR))" && \
  sh "$(VER_SCRIPT)" -m "$(_VER_MACH)" -i "$(_VER_IDENT)" && \
  : > "$(VER_HDR)" && echo ok)
  endif

endif


.PHONY: genconfig newvers config-regen

genconfig:
	@mkdir -p mk "$(dir $(OPT_HDR))"
	@awk -v gen_mk="$(GEN_MK).tmp" -f "$(CFG_AWK)" "$(CONFIG_FILE)" > "$(OPT_HDR).tmp"
	@mv "$(GEN_MK).tmp" "$(GEN_MK)"
	@mv "$(OPT_HDR).tmp" "$(OPT_HDR)"

newvers:
	@mkdir -p "$(S)" "$(dir $(VER_HDR))"

	@sh "$(VER_SCRIPT)" -m "$(_VER_MACH)" -i "$(_VER_IDENT)"
	@: > "$(VER_HDR)"


config-regen:
	@rm -f "$(GEN_MK)" "$(OPT_HDR)" "$(VER_HDR)" "$(S)/.version" version vers.c vers.o "$(SHADOW_GEN)"

	@$(MAKE) genconfig newvers
