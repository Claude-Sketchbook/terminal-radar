// sweep.c - a tiny 180-degree terminal radar.
//
// Build:  cc -O2 -o sweep sweep.c -lm        (or: make)
// Demo:   ./sweep               animated demo with fixed targets
//         ./sweep 1             print a single frame and exit
// Live:   ./sweep --live [max_cm]
//         reads lines "angle,distance_cm" from stdin, e.g. from a serial port:
//             stty -F /dev/ttyUSB0 9600 raw && ./sweep --live 200 < /dev/ttyUSB0
#define _DEFAULT_SOURCE
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <time.h>
#include <unistd.h>

#define W 61
#define H 17
#define R 28.0            /* radius in columns (rows are ~2x taller) */
#define MAXHIT 64
#define FRAME_MS 60

typedef struct { double angle, dist, t; } Hit;      /* degrees, 0..1 of range, seconds */

static const Hit demo_targets[] = {{35, 0.55, 0}, {80, 0.80, 0}, {128, 0.35, 0}, {160, 0.70, 0}};

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void plot(char g[H][W + 1], double deg, double r, char c) {
    double a = deg * M_PI / 180.0;
    int x = (int)lround(W / 2 + cos(a) * r * R);
    int y = (int)lround((H - 1) - sin(a) * r * R / 2.0);
    if (x >= 0 && x < W && y >= 0 && y < H) g[y][x] = c;
}

static void base(char g[H][W + 1]) {
    for (int y = 0; y < H; y++) { memset(g[y], ' ', W); g[y][W] = 0; }
    for (int ring = 1; ring <= 3; ring++)
        for (double d = 0; d <= 180; d += 1.5) plot(g, d, ring / 3.0, '.');
}

static void beam(char g[H][W + 1], double sweep) {
    for (int t = 0; t < 4; t++)                      /* trailing glow */
        for (double r = 0.05; r <= 1.0; r += 0.025)
            plot(g, sweep - t * 3.0, r, t == 0 ? '#' : (t == 1 ? '+' : '-'));
}

static void show(char g[H][W + 1], const char *title, const char *footer) {
    plot(g, 90, 0.0, 'A');
    printf("\033[H\033[J  %s\n", title);
    for (int y = 0; y < H; y++) puts(g[y]);
    printf("  0%*s180\n", W - 6, "");
    if (footer) printf("  %s\n", footer);
    fflush(stdout);
}

/* ---------- demo mode ---------- */
static void demo(int frames) {
    for (int f = 0; frames == 0 || f < frames; f++) {
        double sweep = frames == 1 ? 80.0 : fmod(f * 4.0, 360.0);
        if (sweep > 180.0) sweep = 360.0 - sweep;    /* bounce back and forth */
        char g[H][W + 1], title[64];
        base(g);
        beam(g, sweep);
        for (size_t i = 0; i < sizeof demo_targets / sizeof *demo_targets; i++) {
            double diff = fabs(demo_targets[i].angle - sweep);
            if (diff < 25.0) plot(g, demo_targets[i].angle, demo_targets[i].dist, diff < 8 ? '@' : 'o');
        }
        snprintf(title, sizeof title, "GW-RADAR  sweep %5.1f deg", sweep);
        show(g, title, NULL);
        if (frames != 1) usleep(FRAME_MS * 1000);
    }
}

/* ---------- live mode ---------- */
static Hit hits[MAXHIT];
static int nhits;                                    /* ring buffer: next slot = nhits % MAXHIT */

/* parse "angle,distance"; ignore anything else (debug text, blank lines, ...) */
static int parse(const char *line, double *angle, double *dist) {
    return sscanf(line, " %lf , %lf", angle, dist) == 2 && *angle >= 0 && *angle <= 180 && *dist >= 0;
}

static void live(double max_cm) {
    char buf[256], last[64] = "waiting for data...";
    size_t len = 0;
    int eof = 0;
    double last_angle = -1;
    for (;;) {
        fd_set fds;
        struct timeval tv = {0, FRAME_MS * 1000};
        FD_ZERO(&fds);
        FD_SET(0, &fds);
        if (!eof && select(1, &fds, NULL, NULL, &tv) > 0) {
            ssize_t n = read(0, buf + len, sizeof buf - len - 1);
            if (n <= 0) eof = 1;
            else len += (size_t)n;
        } else if (eof) usleep(FRAME_MS * 1000);

        for (char *nl; (nl = memchr(buf, '\n', len)) != NULL; ) {   /* consume whole lines */
            *nl = 0;
            double a, d;
            if (parse(buf, &a, &d)) {
                Hit h = {a, d / max_cm > 1.0 ? 1.0 : d / max_cm, now()};
                hits[nhits++ % MAXHIT] = h;
                last_angle = a;
                snprintf(last, sizeof last, "last: %.0f deg, %.1f cm", a, d);
            }
            len -= (size_t)(nl - buf) + 1;
            memmove(buf, nl + 1, len);
        }
        if (len >= sizeof buf - 1) len = 0;                          /* overlong junk line */

        char g[H][W + 1], title[64];
        base(g);
        if (last_angle >= 0) beam(g, last_angle);
        for (int i = 0; i < nhits && i < MAXHIT; i++) {
            double age = now() - hits[i].t;
            if (age < 4.0) plot(g, hits[i].angle, hits[i].dist, age < 1.0 ? '@' : (age < 2.5 ? 'o' : '.'));
        }
        snprintf(title, sizeof title, "GW-RADAR LIVE  range %.0f cm", max_cm);
        show(g, title, last);
        if (eof && nhits > 0 && now() - hits[(nhits - 1) % MAXHIT].t > 4.0) break;   /* input ended and faded */
        if (eof && nhits == 0) break;
    }
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--live") == 0) {
        double max_cm = argc > 2 ? atof(argv[2]) : 200.0;
        live(max_cm > 0 ? max_cm : 200.0);
    } else {
        demo(argc > 1 ? atoi(argv[1]) : 0);
    }
    return 0;
}
