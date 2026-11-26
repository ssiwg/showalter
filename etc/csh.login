#       @(#)profile.csh     5.3 (Baja) 11/24/26
#	@(#)profile.csh	5.2 (Berkeley) 5/11/90
#
# System-wide startup file for csh(1) and tcsh(1).

set path = ( /sbin /usr/sbin /bin /usr/bin /usr/games /usr/local/bin /usr/local/sbin )

if ( ! $?HOME ) then
	setenv HOME /
endif

if ( ! $?TERM ) then
	setenv TERM vt100
endif

setenv BLOCKSIZE K

switch ("$TERM")
case dumb:
case dialup:
case network:
case switch:
case unknown:
	setenv TERM vt100
	breaksw
case xterm*:
case rxvt*:
case screen*:
case tmux*:
case alacritty:
case foot:
	breaksw
case vt100:
case vt102:
case vt220:
case wsvt25:
case ansi:
	breaksw
default:
	breaksw
endsw

if ( $?prompt ) then
	set noclobber
	set history = 100
	set savehist = ( 100 merge )
	set mail = ( /var/mail/$USER )

	if ( -x /bin/stty ) then
		switch ("$TERM")
		case dumb:
			stty -echoe -echok >& /dev/null
			breaksw
		case xterm*:
		case vt100:
		case vt102:
		case vt220:
		case wsvt25:
		case ansi:
			stty dec new crt >& /dev/null
			breaksw
		default:
			stty dec crt >& /dev/null
			breaksw
		endsw
	endif
endif

umask 022

#
# Optional quality-of-life extensions to base Berkeley Unix
#
# alias ll 'ls -l \!* '
# alias h  'history'
#
# if ( -r /etc/motd ) then
#	cat /etc/motd
# endif
#
# if ( -x /usr/games/fortune ) then
#	/usr/games/fortune -s
# endif
