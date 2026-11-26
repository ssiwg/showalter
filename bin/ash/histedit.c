/*	$NetBSD: histedit.c,v 1.75 2026/08/15 10:35:46 christos Exp $	*/

/*-
 * Copyright (c) 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Kenneth Almquist.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <sys/cdefs.h>
#ifndef lint
#if 0
static char sccsid[] = "@(#)histedit.c	8.2 (Berkeley) 5/4/95";
#else
__RCSID("$NetBSD: histedit.c,v 1.75 2026/08/15 10:35:46 christos Exp $");
#endif
#endif /* not lint */

#include <sys/types.h>
#include "shell.h"
#include "myhistedit.h"
#include "error.h"
#include "output.h"

struct var;

void
histedit(void)
{
}

void
sethistsize(const char *hs __unused, int flags __unused, struct var *vp __unused)
{
}

void
sethistfile(const char *hs __unused, int flags __unused, struct var *vp __unused)
{
}

void
sethistappend(const char *s __unused, int flags __unused, struct var *vp __unused)
{
}

void
save_sh_history(void)
{
}

void
setterm(const char *term __unused, int flags __unused, struct var *vp __unused)
{
}

int
inputrc(int argc __unused, char **argv __unused)
{
	out2str("sh: inputrc ignored, not editing\n");
	return 1;
}

void
set_editrc(const char *fname __unused, int flags __unused, struct var *vp __unused)
{
}

void
set_prompt_lit(const char *lit_ch __unused, int flags __unused, struct var *vp __unused)
{
}

int
histcmd(int argc __unused, char **argv __unused)
{
	error("history not active");
	/* NOTREACHED */
}
