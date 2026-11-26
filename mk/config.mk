CONFIG_FILE?=   .config
GEN_MK=         mk/config.gen.mk
OPT_HDR=        head/sys/opt_config.h
VER_HDR=        head/sys/ver.h
VER_SCRIPT=     sys/conf/newvers.sh
CFG_AWK=        mk/genconfig.awk

SHADOW_LST?=    incl.shadow.lst
SHADOW_GEN=     mk/shadow.gen.mk
SHADOW_AWK=     mk/parse_shadow.awk

.if exists(${CONFIG_FILE})
_CFG_SYNC!=     sh -c 'mkdir -p mk head/sys && \
        if [ ! -f ${GEN_MK} ] || [ ! -f ${OPT_HDR} ] || \
           find ${CONFIG_FILE} ${CFG_AWK} -newer ${GEN_MK} 2>/dev/null | grep -q . || \
           find ${CONFIG_FILE} ${CFG_AWK} -newer ${OPT_HDR} 2>/dev/null | grep -q .; then \
                awk -v gen_mk="${GEN_MK}.tmp" -f ${CFG_AWK} ${CONFIG_FILE} > ${OPT_HDR}.tmp && \
                mv ${GEN_MK}.tmp ${GEN_MK} && \
                mv ${OPT_HDR}.tmp ${OPT_HDR}; \
        fi && echo ok'
.endif

.-include "${GEN_MK}"

.if exists(${SHADOW_LST})
_SHADOW_SYNC!=  sh -c 'mkdir -p mk && \
        if [ ! -f ${SHADOW_GEN} ] || \
           find ${SHADOW_LST} -newer ${SHADOW_GEN} 2>/dev/null | grep -q .; then \
                awk -f ${SHADOW_AWK} ${SHADOW_LST} > ${SHADOW_GEN}.tmp && \
                mv ${SHADOW_GEN}.tmp ${SHADOW_GEN}; \
        fi && echo ok'
.endif

.-include "${SHADOW_GEN}"

.if !empty(IDENT)
KERNCONF=       ${IDENT}
.endif

.if empty(MACHINE)
_VER_MACH=      riscv64
.else
_VER_MACH=      ${MACHINE}
.endif

.if empty(KERNCONF)
_VER_IDENT=     GENERIC
.else
_VER_IDENT=     ${KERNCONF}
.endif

.if !exists(${VER_HDR}) && exists(${VER_SCRIPT})
_VER_INIT!=     sh -c 'mkdir -p sys head/sys && \
        sh ${VER_SCRIPT} -m "${_VER_MACH}" -i "${_VER_IDENT}" && \
        : > ${VER_HDR} && echo ok'
.endif

genconfig:
	@mkdir -p mk head/sys
	@awk -v gen_mk="${GEN_MK}.tmp" -f ${CFG_AWK} ${CONFIG_FILE} > ${OPT_HDR}.tmp
	@mv ${GEN_MK}.tmp ${GEN_MK}
	@mv ${OPT_HDR}.tmp ${OPT_HDR}

newvers:
	@mkdir -p sys head/sys
	@sh ${VER_SCRIPT} -m "${_VER_MACH}" -i "${_VER_IDENT}"
	@: > ${VER_HDR}

config-regen:
	@rm -f "${GEN_MK}" "${OPT_HDR}" "${VER_HDR}" sys/.version version vers.c vers.o "${SHADOW_GEN}"
	@${MAKE} genconfig newvers
