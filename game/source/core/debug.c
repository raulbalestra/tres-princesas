#include "debug.h"
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <ogc/lwp_watchdog.h>
#include "particles.h"
#include "render.h"

#if GAME_DEBUG
#include <network.h>
#define NETLOG_PORT 5577
static lwp_t net_thread;
static volatile int net_sock = -1;
static struct sockaddr_in net_dst;
#endif

#define LOG_RING 32
static char log_ring[LOG_RING][120];
static volatile int log_head = 0, log_sent = 0;

static u64 frame_t0;
static float cpu_ms = 0, cpu_ms_peak = 0, fps = 60;
static u32 fps_frames = 0;
static u64 fps_t0 = 0;

#if GAME_DEBUG
static void *net_main(void *arg) {
    (void)arg;
    char ip[16] = {0};
    if (if_config(ip, NULL, NULL, true, 20) < 0) return NULL;
    int s = net_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0) return NULL;
    memset(&net_dst, 0, sizeof net_dst);
    net_dst.sin_family = AF_INET;
    net_dst.sin_port = htons(NETLOG_PORT);
    inet_aton(NETLOG_HOST, &net_dst.sin_addr);
    if (strcmp(NETLOG_HOST, "0.0.0.0") == 0) net_dst.sin_addr.s_addr = INADDR_BROADCAST;
    net_sock = s;
    char hello[64];
    snprintf(hello, sizeof hello, "[wii] netlog up, console ip %s", ip);
    net_sendto(s, hello, strlen(hello), 0, (struct sockaddr *)&net_dst, sizeof net_dst);
    /* flush messages buffered during boot, then keep pumping */
    while (1) {
        while (log_sent != log_head) {
            const char *m = log_ring[log_sent % LOG_RING];
            net_sendto(s, m, strlen(m), 0, (struct sockaddr *)&net_dst, sizeof net_dst);
            log_sent++;
        }
        usleep(20000);
    }
    return NULL;
}
#endif

void debug_init(void) {
    fps_t0 = time_ms();
#if GAME_DEBUG
    LWP_CreateThread(&net_thread, net_main, NULL, NULL, 16 * 1024, 40);
#endif
}

void netlog(const char *fmt, ...) {
    char *dst = log_ring[log_head % LOG_RING];
    int n = snprintf(dst, 120, "[%6u] ", (unsigned)g_frame);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(dst + n, 120 - n, fmt, ap);
    va_end(ap);
    if (log_head - log_sent >= LOG_RING - 1) log_sent = log_head - (LOG_RING - 2);   /* drop oldest */
    log_head++;
}

void debug_frame_begin(void) { frame_t0 = gettime(); }

void debug_frame_cpu_end(void) {
    cpu_ms = ticks_to_microsecs(diff_ticks(frame_t0, gettime())) / 1000.0f;
    if (cpu_ms > cpu_ms_peak) cpu_ms_peak = cpu_ms;
    fps_frames++;
    u64 now = time_ms();
    if (now - fps_t0 >= 1000) {
        fps = fps_frames * 1000.0f / (now - fps_t0);
        fps_frames = 0;
        fps_t0 = now;
        if (g_debug) netlog("fps %.1f cpu %.2fms peak %.2fms", fps, cpu_ms, cpu_ms_peak);
        cpu_ms_peak = 0;
    }
}

void debug_overlay_draw(int entities) {
    if (!g_debug) return;
    struct mallinfo mi = mallinfo();
    u32 mem2_free = (u32)SYS_GetArena2Hi() - (u32)SYS_GetArena2Lo();
    u32 mem1_free = (u32)SYS_GetArena1Hi() - (u32)SYS_GetArena1Lo();
    r_rect(8, 8, 300, 104, RGBA(0, 0, 0, 160));
    u32 c = fps >= 58 ? RGBA(140, 255, 140, 255) : (fps >= 29 ? RGBA(255, 220, 120, 255) : RGBA(255, 120, 120, 255));
    text_printf(FONT_UI, 16, 12, 0.7f, c, "FPS %.1f  CPU %.2f ms (%.0f%%)", fps, cpu_ms, cpu_ms / 16.67f * 100);
    text_printf(FONT_UI, 16, 30, 0.7f, 0xFFFFFFFF, "heap %u KB  MEM1 free %u KB", (unsigned)(mi.uordblks / 1024), (unsigned)(mem1_free / 1024));
    text_printf(FONT_UI, 16, 48, 0.7f, 0xFFFFFFFF, "MEM2 free %u KB", (unsigned)(mem2_free / 1024));
    text_printf(FONT_UI, 16, 66, 0.7f, 0xFFFFFFFF, "draws %d quads %d", r_stat_draws, r_stat_quads);
    text_printf(FONT_UI, 16, 84, 0.7f, 0xFFFFFFFF, "ents %d  parts %d  %dx480  rev %s", entities, particles_active(), SCREEN_W, GAME_REV);
}
