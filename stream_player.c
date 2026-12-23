#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#define STREAM_URL "https://video04.logicahost.com.br/tvbeltrao/tvbeltrao/main_stream.m3u8"

static const char *mpv_args[]    = {"mpv", "--force-window=immediate", STREAM_URL, NULL};
static const char *vlc_args[]    = {"vlc", STREAM_URL, NULL};
static const char *ffplay_args[] = {"ffplay", "-autoexit", "-loglevel", "warning", STREAM_URL, NULL};
static const char *mpv_flatpak_args[] = {"flatpak", "run", "io.mpv.Mpv", STREAM_URL, NULL};
static const char *vlc_flatpak_args[] = {"flatpak", "run", "org.videolan.VLC", STREAM_URL, NULL};
static const char *celluloid_args[] = {"celluloid", STREAM_URL, NULL};
static const char *totem_args[]  = {"totem", STREAM_URL, NULL};
static const char *parole_args[] = {"parole", STREAM_URL, NULL};

static int is_executable(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    if (!S_ISREG(st.st_mode)) return 0;
    return access(path, X_OK) == 0;
}

static int find_in_path(const char *name, char *out, size_t outsz) {
    const char *path = getenv("PATH");
    const char *p;
    const char *end;
    size_t len;

    if (!path || !*path) return 0;

    p = path;
    while (*p) {
        end = strchr(p, ':');
        len = end ? (size_t)(end - p) : strlen(p);
        if (len == 0) {
            /* empty entry means current dir */
            if (snprintf(out, outsz, "./%s", name) < (int)outsz && is_executable(out)) return 1;
        } else {
            if (len + 1 + strlen(name) + 1 <= outsz) {
                memcpy(out, p, len);
                out[len] = '/';
                strcpy(out + len + 1, name);
                if (is_executable(out)) return 1;
            }
        }
        if (!end) break;
        p = end + 1;
    }
    return 0;
}

static int command_exists(const char *name) {
    char buf[4096];
    return find_in_path(name, buf, sizeof(buf));
}

static void run_player(const char *name, char *const argv[]) {
    printf("Player encontrado: %s\n", name);
    printf("Abrindo stream: %s\n", STREAM_URL);
    fflush(stdout);
    execvp(argv[0], argv);
    perror("Falha ao executar o player");
    exit(1);
}

int main(void) {
    char pathbuf[4096];

    /* Ordem de preferência: players nativos com bom suporte a HLS/m3u8 */
    const struct {
        const char *cmd;
        const char *label;
        char *const *argv;
    } candidates[] = {
        {"mpv",      "mpv",      (char *const *)mpv_args},
        {"vlc",      "vlc",      (char *const *)vlc_args},
        {"ffplay",   "ffplay",   (char *const *)ffplay_args},
        {"celluloid","celluloid",(char *const *)celluloid_args},
        {"totem",    "totem",    (char *const *)totem_args},
        {"parole",   "parole",   (char *const *)parole_args},
        {"smplayer", "smplayer", (char *const *)(const char *[]){"smplayer", STREAM_URL, NULL}},
    };
    size_t n = sizeof(candidates) / sizeof(candidates[0]);
    size_t i;

    printf("Procurando player de vídeo compatível com streaming...\n");

    for (i = 0; i < n; i++) {
        if (find_in_path(candidates[i].cmd, pathbuf, sizeof(pathbuf))) {
            printf("Encontrado: %s (%s)\n", candidates[i].label, pathbuf);
            run_player(candidates[i].label, candidates[i].argv);
        }
    }

    /* Fallback: flatpak (mpv/vlc) */
    if (command_exists("flatpak")) {
        /* tenta mpv via flatpak */
        if (system("flatpak info io.mpv.Mpv >/dev/null 2>&1") == 0) {
            printf("Encontrado: io.mpv.Mpv (flatpak)\n");
            run_player("flatpak io.mpv.Mpv", (char *const *)mpv_flatpak_args);
        }
        if (system("flatpak info org.videolan.VLC >/dev/null 2>&1") == 0) {
            printf("Encontrado: org.videolan.VLC (flatpak)\n");
            run_player("flatpak org.videolan.VLC", (char *const *)vlc_flatpak_args);
        }
    }

    fprintf(stderr,
            "Nenhum player compatível com streaming foi encontrado.\n"
            "Instale um dos seguintes: mpv, vlc, ffplay (ffmpeg), celluloid, totem ou parole.\n");
    return 1;
}
