/* Debugging: on-screen overlay (FPS, frame CPU time, memory, entity/particle counts, draw calls)
 * and UDP network logging to tools/netlog.py on the PC (DEBUG=1 builds, port 5577).
 * Messages logged before the network is up are buffered and sent once it connects. */
#pragma once
#include "core.h"

void debug_init(void);
void netlog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void debug_frame_begin(void);
void debug_frame_cpu_end(void);   /* call before vsync wait */
void debug_overlay_draw(int entities);
