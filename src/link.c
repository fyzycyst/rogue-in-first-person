/* link.c - runs rogue-core as a child process and talks to it over two pipes. */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "game.h"

extern char **environ;
Link lk;

static void core_path(char *out, size_t n)
{
    const char *e = getenv("ROGUE_CORE");
    if (e) snprintf(out, n, "%s", e);
    else snprintf(out, n, "%srogue-core", GetApplicationDirectory());
}

bool link_start(unsigned seed, const char *restore, const char *name, const char *savepath, const char *journal)
{
    int in[2], out[2];
    char exe[1024], sd[24], opts[800], nm[40], var[840];
    char *av[8]; int ac = 0; char dir[600];
    link_stop();
    rf_snap *q = lk.q; int cap = lk.qcap;
    memset(&lk, 0, sizeof lk); lk.q = q; lk.qcap = cap;
    signal(SIGPIPE, SIG_IGN);
    core_path(exe, sizeof exe);
    snprintf(nm, sizeof nm, "%s", name && *name ? name : "Rogue");
    for (char *p = nm; *p; p++) if (*p == ',' || *p == '=') *p = ' ';    /* option separators */
    snprintf(opts, sizeof opts, "name=%s,file=%s", nm, savepath);
    snprintf(var, sizeof var, "ROGUEOPTS=%s", opts);
    snprintf(sd, sizeof sd, "%u", seed);
    snprintf(dir, sizeof dir, "%s/saves", data_dir);
    av[ac++] = exe; av[ac++] = "--dir"; av[ac++] = dir;
    if (restore) { av[ac++] = "--restore"; av[ac++] = (char *)restore; }
    else { av[ac++] = "--seed"; av[ac++] = sd; }
    av[ac] = NULL;

    int ne = 0; while (environ[ne]) ne++;
    char **ev = calloc((size_t)ne + 2, sizeof *ev); int k = 0;
    for (int i = 0; i < ne; i++) if (strncmp(environ[i], "ROGUEOPTS=", 10)) ev[k++] = environ[i];
    ev[k++] = var;

    if (pipe(in) || pipe(out)) { free(ev); return false; }
    int fds[4] = { in[0], in[1], out[0], out[1] };
    for (int i = 0; i < 4; i++) fcntl(fds[i], F_SETFD, FD_CLOEXEC);
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, in[0], 0);
    posix_spawn_file_actions_adddup2(&fa, out[1], 1);
    pid_t pid;
    int r = posix_spawn(&pid, exe, &fa, NULL, av, ev);
    posix_spawn_file_actions_destroy(&fa);
    free(ev);
    close(in[0]); close(out[1]);
    if (r) { TraceLog(LOG_ERROR, "cannot start %s: %s", exe, strerror(r)); close(in[1]); close(out[0]); return false; }
    lk.pid = pid; lk.to = in[1]; lk.from = out[0];
    fcntl(lk.from, F_SETFL, O_NONBLOCK);
    lk.running = true; lk.sent_at = GetTime();
    if (journal && (lk.journal = fopen(journal, "wb"))) {
        fprintf(lk.journal, "rogue-fps journal 1\n%s %s\nopts %s\nkeys\n", restore ? "restore" : "seed", restore ? restore : sd, opts);
        fflush(lk.journal);
    }
    return true;
}

void link_poll(void)
{
    if (!lk.running) return;
    for (;;) {
        ssize_t n = read(lk.from, lk.part + lk.partn, sizeof lk.part - lk.partn);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) return;                          /* nothing yet */
        if (n == 0) { lk.dead = true; lk.running = false; return; }
        lk.partn += (size_t)n;
        if (lk.partn > sizeof lk.part) lk.partn = 0;
        if (lk.partn < sizeof(rf_snap)) continue;
        lk.partn = 0;
        if (lk.qn == lk.qcap) { lk.qcap = lk.qcap ? lk.qcap * 2 : 64; lk.q = realloc(lk.q, sizeof(rf_snap) * (size_t)lk.qcap); }
        memcpy(&lk.q[lk.qn++], lk.part, sizeof(rf_snap));
        if (lk.q[lk.qn - 1].type != RF_FRAME) lk.sent_at = 0;
    }
}

static bool put(const void *p, size_t n)
{
    const char *c = p;
    while (n) {
        ssize_t k = write(lk.to, c, n);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) { lk.dead = true; lk.running = false; return false; }
        c += k; n -= (size_t)k;
    }
    return true;
}

void link_key(int k)
{
    unsigned char c = (unsigned char)k;
    if (!lk.running) return;
    if (lk.journal) { fputc(c, lk.journal); fflush(lk.journal); }
    lk.sent_at = GetTime();
    put(&c, 1);
}

/* Only valid while the core waits for a key. Blocks for the few milliseconds it takes. */
bool link_side_save(const char *path)
{
    unsigned char h[4] = { RF_ESCAPE, 'S', 0, 0 };
    size_t n = strlen(path); int had = lk.qn;
    if (!lk.running) return false;
    h[2] = n & 255; h[3] = (unsigned char)(n >> 8);
    unlink(path);
    if (!put(h, 4) || !put(path, n)) return false;
    double t0 = GetTime();
    while (lk.running && lk.qn == had && GetTime() - t0 < 3) {
        struct pollfd p = { lk.from, POLLIN, 0 };
        poll(&p, 1, 50); link_poll();
    }
    if (lk.qn > had) lk.qn = had;                   /* the same prompt, repeated */
    return access(path, R_OK) == 0;
}

void link_stop(void)
{
    if (lk.journal) { fclose(lk.journal); lk.journal = NULL; }
    if (lk.pid > 0) {
        if (lk.to) close(lk.to);
        if (lk.from) close(lk.from);
        kill(lk.pid, SIGKILL);
        while (waitpid(lk.pid, NULL, 0) < 0 && errno == EINTR) ;
    }
    lk.pid = 0; lk.to = lk.from = 0; lk.running = false; lk.qn = 0;
}
