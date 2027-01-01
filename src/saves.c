/* saves.c - save files, the note beside each one, the top ten and settings. */
#include <dirent.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "game.h"

char data_dir[512];
Config cfg = { .sens = 1, .fov = 66, .volume = .7f, .minimap = 1, .first_launch = 1 };

static void sub(char *o, size_t n, const char *a) { snprintf(o, n, "%s/%s", data_dir, a); }

void saves_init(const char *over)
{
    char p[600];
    const char *home = getenv("HOME");
    if (!home || !*home) { struct passwd *w = getpwuid(getuid()); home = w ? w->pw_dir : "."; }
    if (over) snprintf(data_dir, sizeof data_dir, "%s", over);
    else {
#ifdef __APPLE__
        snprintf(p, sizeof p, "%s/Library/Application Support", home); mkdir(p, 0755);
        snprintf(data_dir, sizeof data_dir, "%s/Library/Application Support/RogueFirstPerson", home);
#else
        snprintf(p, sizeof p, "%s/.local", home); mkdir(p, 0755);
        snprintf(p, sizeof p, "%s/.local/share", home); mkdir(p, 0755);
        snprintf(data_dir, sizeof data_dir, "%s/.local/share/rogue-first-person", home);
#endif
    }
    mkdir(data_dir, 0755);
    sub(p, sizeof p, "saves"); mkdir(p, 0755);
    sub(p, sizeof p, "journals"); mkdir(p, 0755);
}

void config_load(void)
{
    char p[600], k[32], v[64], line[128]; sub(p, sizeof p, "settings.txt");
    struct passwd *w = getpwuid(getuid());
    snprintf(cfg.name, sizeof cfg.name, "%.20s", w && w->pw_name ? w->pw_name : "Rogue");
    if (cfg.name[0] >= 'a' && cfg.name[0] <= 'z') cfg.name[0] -= 32;
    FILE *f = fopen(p, "r"); if (!f) return;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%31s %63[^\n]", k, v) != 2) continue;
        if (!strcmp(k, "sensitivity")) cfg.sens = Clamp((float)atof(v), .1f, 5);
        else if (!strcmp(k, "fov")) cfg.fov = Clamp((float)atof(v), 45, 95);
        else if (!strcmp(k, "volume")) cfg.volume = Clamp((float)atof(v), 0, 1);
        else if (!strcmp(k, "invert")) cfg.invert = atoi(v);
        else if (!strcmp(k, "minimap")) cfg.minimap = atoi(v);
        else if (!strcmp(k, "crisp")) cfg.crisp = atoi(v);
        else if (!strcmp(k, "fullscreen")) cfg.fullscreen = atoi(v);
        else if (!strcmp(k, "seen_keymap")) cfg.first_launch = !atoi(v);
        else if (!strcmp(k, "name")) snprintf(cfg.name, sizeof cfg.name, "%.20s", v);
    }
    fclose(f);
}
void config_save(void)
{
    char p[600]; sub(p, sizeof p, "settings.txt");
    FILE *f = fopen(p, "w"); if (!f) return;
    fprintf(f, "sensitivity %.2f\nfov %.0f\nvolume %.2f\ninvert %d\nminimap %d\ncrisp %d\nfullscreen %d\nseen_keymap %d\nname %s\n",
            cfg.sens, cfg.fov, cfg.volume, cfg.invert, cfg.minimap, cfg.crisp, cfg.fullscreen, !cfg.first_launch, cfg.name);
    fclose(f);
}

bool file_copy(const char *a, const char *b)
{
    char buf[8192]; size_t n; bool ok = true;
    FILE *i = fopen(a, "rb"); if (!i) return false;
    unlink(b);
    FILE *o = fopen(b, "wb"); if (!o) { fclose(i); return false; }
    while ((n = fread(buf, 1, sizeof buf, i)) > 0) if (fwrite(buf, 1, n, o) != n) ok = false;
    fclose(i); if (fclose(o)) ok = false;
    return ok;
}

void save_paths(const char *id, char *sav, char *info)
{
    if (sav) snprintf(sav, 600, "%s/saves/%s.sav", data_dir, id);
    if (info) snprintf(info, 600, "%s/saves/%s.txt", data_dir, id);
}

bool save_write_info(const SaveInfo *s)
{
    char p[600]; save_paths(s->id, NULL, p);
    FILE *f = fopen(p, "w"); if (!f) return false;
    fprintf(f, "name %s\nlevel %d\ngold %d\nxl %d\nwhen %ld\nmodes %s\nreloaded %d\nclean %d\nauto %d\n",
            s->name, s->level, s->gold, s->xl, s->when, s->history, s->reloaded, s->clean, s->automatic);
    return fclose(f) == 0;
}

static int newest(const void *a, const void *b)
{ long x = ((const SaveInfo *)a)->when, y = ((const SaveInfo *)b)->when; return x < y ? 1 : x > y ? -1 : 0; }

int saves_list(SaveInfo *out, int max)
{
    char p[600], line[200], k[32], v[128]; int n = 0; struct dirent *e;
    sub(p, sizeof p, "saves");
    DIR *d = opendir(p); if (!d) return 0;
    while (n < max && (e = readdir(d))) {
        size_t l = strlen(e->d_name);
        if (l < 5 || l > 39 || strcmp(e->d_name + l - 4, ".sav")) continue;
        SaveInfo s = { 0 };
        snprintf(s.id, sizeof s.id, "%.*s", (int)(l - 4), e->d_name);
        save_paths(s.id, s.path, p);
        snprintf(s.name, sizeof s.name, "Rogue"); snprintf(s.history, sizeof s.history, "Standard");
        s.clean = 1;
        FILE *f = fopen(p, "r");
        if (f) {
            while (fgets(line, sizeof line, f)) {
                if (sscanf(line, "%31s %127[^\n]", k, v) != 2) continue;
                if (!strcmp(k, "name")) snprintf(s.name, sizeof s.name, "%.31s", v);
                else if (!strcmp(k, "level")) s.level = atoi(v);
                else if (!strcmp(k, "gold")) s.gold = atoi(v);
                else if (!strcmp(k, "xl")) s.xl = atoi(v);
                else if (!strcmp(k, "when")) s.when = atol(v);
                else if (!strcmp(k, "modes")) snprintf(s.history, sizeof s.history, "%.95s", v);
                else if (!strcmp(k, "reloaded")) s.reloaded = atoi(v);
                else if (!strcmp(k, "clean")) s.clean = atoi(v);
                else if (!strcmp(k, "auto")) s.automatic = atoi(v);
            }
            fclose(f);
        }
        const char *c = strrchr(s.history, ','); c = c ? c + 1 : s.history;
        s.last_mode = !strcmp(c, "Hardcore") ? MODE_HARDCORE : MODE_STANDARD;
        out[n++] = s;
    }
    closedir(d);
    qsort(out, (size_t)n, sizeof *out, newest);
    return n;
}

void save_delete(const SaveInfo *s)
{
    char a[600], b[600]; save_paths(s->id, a, b); unlink(a); unlink(b);
}

int scores_load(Score *out, int max)
{
    char p[600], line[400]; int n = 0; sub(p, sizeof p, "scores.txt");
    FILE *f = fopen(p, "r"); if (!f) return 0;
    while (n < max && fgets(line, sizeof line, f)) {
        Score s = { 0 };
        if (sscanf(line, "%d\t%d\t%d\t%d\t%ld\t%31[^\t]\t%47[^\t]\t%95[^\n]", &s.gold, &s.level, &s.how, &s.star, &s.when, s.name, s.killer, s.history) >= 7) out[n++] = s;
    }
    fclose(f);
    return n;
}

int scores_add(const Score *s)
{
    Score t[11]; int n = scores_load(t, 10), r = n; char p[600];
    if (s->gold <= 0) return -1;                    /* as in Rogue: no gold, no entry */
    while (r > 0 && t[r - 1].gold < s->gold) r--;
    if (r >= 10) return -1;
    for (int i = n; i > r; i--) t[i] = t[i - 1];
    t[r] = *s; if (n < 10) n++;
    sub(p, sizeof p, "scores.txt");
    FILE *f = fopen(p, "w"); if (!f) return r;
    for (int i = 0; i < n; i++) fprintf(f, "%d\t%d\t%d\t%d\t%ld\t%s\t%s\t%s\n", t[i].gold, t[i].level, t[i].how, t[i].star, t[i].when,
                                        t[i].name, t[i].killer[0] ? t[i].killer : "-", t[i].history);
    fclose(f);
    return r;
}
