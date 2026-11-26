/*      $Id: main.c,v 1.6 2026/11/24 15:35:00 giw Exp $ */

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>

#include "resolvd.h"

#ifdef USE_LIBBSD
#include <bsd/stdlib.h>
#include <bsd/unistd.h>
extern char **environ;
#endif

static volatile sig_atomic_t g_reload = 0;
static volatile sig_atomic_t g_quit = 0;

static void
on_hup(int signo)
{
        (void)signo;
        g_reload = 1;
}

static void
on_term(int signo)
{
        (void)signo;
        g_quit = 1;
}

static void
usage(void)
{
        fprintf(stderr, "usage: resolvd [-d] [-f config]\n");
        exit(1);
}

static int
nr_daemon(int nochdir, int noclose)
{
        pid_t pid;
        int devnull;

        pid = fork();
        if (pid < 0)
                return -1;
        if (pid > 0)
                _exit(0);

        if (setsid() < 0)
                return -1;

        pid = fork();
        if (pid < 0)
                return -1;
        if (pid > 0)
                _exit(0);

        if (!nochdir) {
                if (chdir("/") < 0)
                        return -1;
        }

        if (!noclose) {
                devnull = open("/dev/null", O_RDWR);
                if (devnull < 0)
                        return -1;
                (void)dup2(devnull, STDIN_FILENO);
                (void)dup2(devnull, STDOUT_FILENO);
                (void)dup2(devnull, STDERR_FILENO);
                if (devnull > STDERR_FILENO)
                        close(devnull);
        }

        return 0;
}

static const char *
bind_hint(int err)
{
        switch (err) {
        case EACCES:
#ifdef EPERM
        case EPERM:
#endif
                return "permission denied (port < 1024 requires root or privileges)";
        case EADDRINUSE:
                return "address and port already in use by another process";
        case EADDRNOTAVAIL:
                return "requested local IPv4 address is not assigned to any interface";
        case EAFNOSUPPORT:
                return "AF_INET UDP sockets not supported by kernel";
        case ENETDOWN:
                return "network interface is down";
        default:
                return "check address, port, privileges, and kernel socket limits";
        }
}

static int
bind_udp(const struct in_addr *addr, uint16_t port)
{
        int s;
        int one = 1;
        int serrno;
        char addr_buf[INET_ADDRSTRLEN];
        struct sockaddr_in sin;

        if (inet_ntop(AF_INET, addr, addr_buf, (socklen_t)sizeof(addr_buf))
            == NULL) {
                nr_strlcpy(addr_buf, inet_ntoa(*addr), sizeof(addr_buf));
        }

        syslog(LOG_DEBUG, "creating AF_INET SOCK_DGRAM socket for %s:%u",
            addr_buf, (unsigned int)port);

        s = socket(AF_INET, SOCK_DGRAM, 0);
        if (s < 0) {
                serrno = errno;
                syslog(LOG_ERR,
                    "socket(AF_INET, SOCK_DGRAM, 0) failed for %s:%u: %s (errno=%d): %s",
                    addr_buf, (unsigned int)port, strerror(serrno), serrno,
                    bind_hint(serrno));
                return -1;
        }

        if (setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one,
            (socklen_t)sizeof(one)) < 0) {
                serrno = errno;
                syslog(LOG_WARNING,
                    "setsockopt(fd=%d, SOL_SOCKET, SO_REUSEADDR) failed on %s:%u: %s (errno=%d)",
                    s, addr_buf, (unsigned int)port, strerror(serrno),
                    serrno);
        }

        memset(&sin, 0, sizeof(sin));
        sin.sin_family = AF_INET;
        sin.sin_addr = *addr;
        sin.sin_port = htons(port);

        if (bind(s, (struct sockaddr *)&sin, (socklen_t)sizeof(sin)) < 0) {
                serrno = errno;
                syslog(LOG_ERR,
                    "bind(fd=%d, %s:%u, len=%lu) failed: %s (errno=%d): %s",
                    s, addr_buf, (unsigned int)port,
                    (unsigned long)sizeof(sin), strerror(serrno), serrno,
                    bind_hint(serrno));
                if (close(s) < 0) {
                        syslog(LOG_WARNING,
                            "close(fd=%d) after failed bind failed: %s (errno=%d)",
                            s, strerror(errno), errno);
                }
                return -1;
        }

        syslog(LOG_INFO, "bound UDP socket fd=%d to %s:%u", s, addr_buf,
            (unsigned int)port);
        return s;
}

int
main(int argc, char **argv)
{
        const char *cfg_path = RESOLVR_CONF_PATH;
        int foreground = 0;
        int log_opts;
        int ch;
        int sockfd;
        struct resolver_cfg cfg;
        struct sigaction sa;

        while ((ch = getopt(argc, argv, "df:")) != -1) {
                switch (ch) {
                case 'd':
                        foreground = 1;
                        break;
                case 'f':
                        cfg_path = optarg;
                        break;
                default:
                        usage();
                        break;
                }
        }

        log_opts = LOG_NDELAY | LOG_PID;
        if (foreground)
                log_opts |= LOG_PERROR;

        openlog("resolvd", log_opts,
            foreground ? LOG_USER : LOG_DAEMON);

#ifdef USE_LIBBSD
        setproctitle_init(argc, argv, environ);
        setproctitle("network resolver daemon");
#endif

        cfg_init_defaults(&cfg);
        if (cfg_load(cfg_path, &cfg) != 0) {
                syslog(LOG_WARNING, "using defaults after failed load of %s",
                    cfg_path);
        }

        if (!foreground) {
                if (nr_daemon(0, 0) < 0) {
                        syslog(LOG_ERR, "daemon: %s (errno=%d)",
                            strerror(errno), errno);
                        closelog();
                        return 1;
                }
        }

        memset(&sa, 0, sizeof(sa));
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = 0;

        sa.sa_handler = on_hup;
        if (sigaction(SIGHUP, &sa, NULL) < 0) {
                syslog(LOG_ERR, "sigaction SIGHUP: %s (errno=%d)",
                    strerror(errno), errno);
                closelog();
                return 1;
        }

        sa.sa_handler = on_term;
        if (sigaction(SIGTERM, &sa, NULL) < 0 ||
            sigaction(SIGINT, &sa, NULL) < 0) {
                syslog(LOG_ERR, "sigaction TERM/INT: %s (errno=%d)",
                    strerror(errno), errno);
                closelog();
                return 1;
        }

        sockfd = bind_udp(&cfg.listen_addr, cfg.listen_port);
        if (sockfd < 0) {
                syslog(LOG_ERR,
                    "startup aborted: failed to bind UDP listener for config %s",
                    cfg_path);
                closelog();
                return 1;
        }

        syslog(LOG_NOTICE, "resolvd listening on %s:%u",
            inet_ntoa(cfg.listen_addr), (unsigned int)cfg.listen_port);

        while (!g_quit) {
                uint8_t pkt[RESOLVR_MAX_PKT];
                struct sockaddr_in from;
                socklen_t fromlen;
                ssize_t nrecv;
                size_t nsend;

                if (g_reload) {
                        g_reload = 0;
                        if (cfg_load(cfg_path, &cfg) != 0) {
                                syslog(LOG_ERR, "reload failed for %s",
                                    cfg_path);
                        }
                }

                fromlen = (socklen_t)sizeof(from);
                nrecv = recvfrom(sockfd, pkt, sizeof(pkt), 0,
                    (struct sockaddr *)&from, &fromlen);
                if (nrecv < 0) {
                        if (errno == EINTR)
                                continue;
                        syslog(LOG_WARNING, "recvfrom: %s (errno=%d)",
                            strerror(errno), errno);
                        continue;
                }

                nsend = wire_handle_query(&cfg, pkt, (size_t)nrecv,
                    sizeof(pkt));
                if (nsend > 0) {
                        ssize_t nsent = sendto(sockfd, pkt, nsend, 0,
                            (struct sockaddr *)&from, fromlen);
                        if (nsent < 0) {
                                syslog(LOG_WARNING, "sendto: %s (errno=%d)",
                                    strerror(errno), errno);
                        }
                }
        }

        syslog(LOG_NOTICE, "resolvd shutting down");
        close(sockfd);
        closelog();
        return 0;
}
