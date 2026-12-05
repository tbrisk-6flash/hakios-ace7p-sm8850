/*
 * HakiOS's own screen: the boot splash, then a small set of rotating pages once userland is up.
 *
 * There is no graphics stack under this kernel: the framebuffer the phone's own firmware set up is memory, and the
 * video console's 8x16 ISO font (iso_font.c) can be scaled up by whole pixels. Everything here is drawn straight
 * into that framebuffer (address, stride and depth in struct vc_info), once every half second:
 *
 *   boot splash (from splash_at, default 3 s)              pages from statuspage_at (default 48 s), one per cycle
 *       HakiOS                                              [1] BOOT COMPLETE   (userland running, self-tests, uptime)
 *       OnePlus Ace 7 Pro (PMS110)                          [2] SYSTEM          (kernel version, build date, cores,
 *       SM8850 | Darwin 22.5.0 | 8 cores                                       memory, drivers, uptime)
 *       [###############...........]  62%                   [3] DETAIL          (S1..S10 self-test stages, ok/...)
 *             starting HakiOS ...                          [4] LOG             (the last lines the kernel console
 *                                                                             printed -- a screen console, which is
 *                                                                             the only one this phone has)
 *
 * Page [1]'s dot blinks once a second, page [1] and [3] show what init actually reported (parsed out of the log by
 * hakios.status.facts.c), and page [4]'s log keeps growing while userland runs: a machine that has stopped is
 * visible as a frozen page.
 *
 * While a page is up the console's text output is suppressed from the screen (hakios_status_mode: vcputc_options in
 * osfmk/console/video_console.c) but every character is still handed to hakios_log_char() below, so the log page
 * shows it. Off unless the payload's cmdline says statuspage=1; splash=0 skips the splash (the boot log stays visible
 * until the pages take over, which is what debugging wants). splash_at=, statuspage_at= and page_cycle= move the
 * timings and the page rotation.
 */
#include <kern/clock.h>
#include <kern/startup.h>
#include <kern/thread_call.h>
#include <libkern/libkern.h>
#include <pexpert/pexpert.h>
#include <sys/systm.h>
#include <console/video_console.h>
#include <arm/machine_routines.h>

#if XNU_KERNEL_PRIVATE
extern struct vc_info vinfo;
extern unsigned char iso_font[];
#endif
extern char version[];                          /* "Darwin Kernel Version 22.5.0: ..." */
extern const char *hakios_drivers(void);        /* the driver names this kernel was built with (hakios.platform.c) */

/* the console stops painting once a page is up (declared in console/video_console.h) */
int hakios_status_mode = 0;

#define FONT_W  8
#define FONT_H  16

/* framebuffer pixel, as the video console's colour table stores them (BGRX) */
#define PX(r, g, b) ((uint32_t)(b) | ((uint32_t)(g) << 8) | ((uint32_t)(r) << 16))

#define PAGES                   4
static thread_call_t status_call;
static uint64_t status_after = 48;      /* seconds: the pages */
static uint64_t splash_after = 3;       /* seconds: the boot splash (0 = no splash, keep the log) */
static uint64_t page_cycle = 8;         /* seconds each page stays */
static int status_page_on;
static int splash_on;

/* a free line some driver wants on the boot page (the touch probe uses it) */
static char status_extra[160];
void
hakios_status_set_extra(const char *text)
{
	strlcpy(status_extra, text, sizeof(status_extra));
}

/* ---- the log the pages show: the console's characters, kept in a ring ---------------------------- */
#define LOG_RING        8192
static char log_ring[LOG_RING];
static unsigned log_written;

void
hakios_log_char(char c)
{
	if (c == '\r') {
		return;
	}
	if (c == '\n' || c == '\t' || (c >= 32 && c < 127)) {
		log_ring[log_written % LOG_RING] = c;
		log_written++;
	}
}

/* ---- the boot facts the pages read out of that log -------------------------------------------- */
#include "hakios.status.facts.c"

/* ---- drawing, straight into the framebuffer ----------------------------------------------------- */
static inline void
fb_px(unsigned int x, unsigned int y, uint32_t colour)
{
	if (x >= vinfo.v_width || y >= vinfo.v_height) {
		return;
	}
	*(volatile uint32_t *)(uintptr_t)(vinfo.v_baseaddr + (uint64_t)y * vinfo.v_rowbytes + (uint64_t)x * 4) = colour;
}

static void
fb_fill(unsigned int x, unsigned int y, unsigned int w, unsigned int h, uint32_t colour)
{
	for (unsigned int yy = y; yy < y + h; yy++) {
		for (unsigned int xx = x; xx < x + w; xx++) {
			fb_px(xx, yy, colour);
		}
	}
}

static void
fb_char(int x, int y, int scale, uint32_t colour, char ch)
{
	unsigned char *glyph;

	if (ch < 32 || ch > 126) {
		ch = '?';
	}
	glyph = &iso_font[(unsigned char)ch * FONT_H];
	for (int row = 0; row < FONT_H; row++) {
		unsigned char bits = glyph[row];
		for (int col = 0; col < FONT_W; col++) {
			if (bits & (1u << col)) {
				fb_fill(x + col * scale, y + row * scale, scale, scale, colour);
			}
		}
	}
}

static int
fb_text(int x, int y, int scale, uint32_t colour, const char *text)
{
	while (*text) {
		fb_char(x, y, scale, colour, *text++);
		x += FONT_W * scale;
	}
	return x;
}

static void
fb_text_center(int y, int scale, uint32_t colour, const char *text)
{
	int width = (int)strlen(text) * FONT_W * scale;
	int x = ((int)vinfo.v_width - width) / 2;

	if (x < 8) {
		x = 8;
	}
	fb_text(x, y, scale, colour, text);
}

/* ---- shared page furniture ----------------------------------------------------------------------- */
static void
draw_frame(void)
{
	fb_fill(0, 0, vinfo.v_width, vinfo.v_height, PX(8, 12, 18));
	fb_fill(0, 0, vinfo.v_width, vinfo.v_height / 90, PX(0, 190, 120));
	fb_fill(0, vinfo.v_height - vinfo.v_height / 90, vinfo.v_width, vinfo.v_height / 90, PX(0, 190, 120));
}

static void
draw_page_dots(int page)
{
	unsigned int w = vinfo.v_width, h = vinfo.v_height;

	for (int i = 0; i < PAGES; i++) {
		uint32_t c = (i == page) ? PX(0, 220, 140) : PX(40, 50, 60);
		fb_fill(w / 2 - 40 + 30 * i, h - h / 7, 14, 14, c);
	}
}

static void
draw_header(const char *subtitle, const char *tag)
{
	int y = (int)(vinfo.v_height / 10);

	fb_text_center(y, 6, PX(0, 220, 140), "HakiOS");                 /* 96 px tall */
	fb_text_center(y + 126, 3, PX(225, 230, 235), "OnePlus Ace 7 Pro (PMS110)");
	if (subtitle != NULL) {
		fb_text_center(y + 194, 2, PX(120, 130, 145), subtitle);
	}
	if (tag != NULL) {
		fb_text_center(y + 242, 2, PX(0, 200, 130), tag);
	}
}

/* "Darwin 22.5.0" out of the kernel's version string */
static const char *
find_text(const char *hay, const char *needle)
{
	for (const char *h = hay; *h; h++) {
		const char *a = h, *b = needle;
		while (*b && *a == *b) {
			a++, b++;
		}
		if (!*b) {
			return h;
		}
	}
	return 0;
}

static void
darwin_line(char *out, size_t size)
{
	const char *v = find_text(version, "Version ");
	const char *name = "Darwin ";
	size_t n = 0;

	if (v != NULL) {
		v += 8;
	}
	while (name[n] != '\0' && n + 1 < size) {
		out[n] = name[n];
		n++;
	}
	if (v != NULL) {
		while (*v != '\0' && *v != ':' && *v != ' ' && n + 1 < size) {
			out[n++] = *v++;
		}
	}
	out[n] = '\0';
}

static void
platform_line(char *out, size_t size)
{
	char darwin[32];
	unsigned cores = ml_get_cpu_count();

	darwin_line(darwin, sizeof(darwin));
	snprintf(out, size, "SM8850  |  %s  |  %u core%s", darwin, cores, cores == 1 ? "" : "s");
}

static void
uptime_text(char *out, size_t size, uint64_t uptime)
{
	snprintf(out, size, "uptime  %02u:%02u:%02u", (unsigned int)(uptime / 3600),
	    (unsigned int)((uptime / 60) % 60), (unsigned int)(uptime % 60));
}

/* "userland: running (holding)" once init says so, "starting" before that */
static void
userland_line(char *out, size_t size)
{
	if (boot_facts.holding) {
		if (boot_facts.alive > 0) {
			snprintf(out, size, "userland: running %d s", boot_facts.alive);
		} else {
			snprintf(out, size, "userland: running (pid 1)");
		}
	} else {
		snprintf(out, size, "userland: starting");
	}
}

/* "self-tests: 41/42 passed", "self-tests: all 42 passed", "self-tests: not run yet" */
static void
selftest_line(char *out, size_t size)
{
	if (!boot_facts.have_summary) {
		snprintf(out, size, "self-tests: not run yet");
		return;
	}
	if (boot_facts.failed == 0) {
		snprintf(out, size, "self-tests: all %u passed", boot_facts.checks);
	} else {
		snprintf(out, size, "self-tests: %u/%u passed", boot_facts.checks - boot_facts.failed,
		    boot_facts.checks);
	}
}

/* ---- page 1: boot complete ----------------------------------------------------------------------- */
static void
draw_boot_page(uint64_t uptime)
{
	unsigned int w = vinfo.v_width, h = vinfo.v_height;
	char line[160], pline[80];
	int ok = !boot_facts.have_summary || boot_facts.failed == 0;
	int y;

	boot_facts_refresh();

	platform_line(pline, sizeof(pline));
	draw_header(pline, NULL);

	fb_fill(w / 8, h / 2 - 170, w - w / 4, 3, PX(40, 55, 65));
	if (ok) {
		fb_text_center(h / 2 - 110, 5, PX(255, 255, 255), "BOOT COMPLETE");
	} else {
		fb_text_center(h / 2 - 110, 5, PX(255, 150, 90), "BOOT INCOMPLETE");
	}

	userland_line(line, sizeof(line));
	fb_text_center(h / 2 + 10, 3, boot_facts.holding ? PX(0, 220, 140) : PX(220, 190, 90), line);
	selftest_line(line, sizeof(line));
	fb_text_center(h / 2 + 76, 3, ok ? PX(0, 220, 140) : PX(230, 120, 90), line);

	/* failures, if any, right under the self-test line */
	y = h / 2 + 130;
	if (boot_facts.failed_shown > 0) {
		for (int i = 0; i < boot_facts.failed_shown; i++) {
			snprintf(line, sizeof(line), "- %s", boot_facts.failed_names[i]);
			fb_text_center(y, 2, PX(230, 120, 90), line);
			y += 28;
		}
	} else if (status_extra[0] != '\0') {
		fb_text_center(y, 2, PX(200, 205, 215), status_extra);
		y += 28;
	} else {
		snprintf(line, sizeof(line), "drivers: %s", hakios_drivers());
		if (strlen(line) * FONT_W * 2 < w - 40) {
			fb_text_center(y, 2, PX(120, 130, 145), line);
			y += 28;
		}
	}

	/* the real uptime of the kernel, and how long init has been holding */
	uptime_text(line, sizeof(line), uptime);
	fb_text_center(h - h / 3, 4, PX(205, 215, 225), line);
	if (uptime & 1) {
		fb_fill(w - w / 6, h - h / 3 + 6, 34, 34, PX(0, 220, 140));
	}

	draw_page_dots(0);
	fb_text_center(h - h / 14, 2, PX(90, 100, 115), "holding, press power to restart");
}

/* ---- page 2: system ------------------------------------------------------------------------------ */
static void
draw_system_page(uint64_t uptime)
{
	unsigned int h = vinfo.v_height;
	char line[120], pline[80], darwin[32];
	const char *build;
	unsigned cores = ml_get_cpu_count();
	uint64_t mem_gb = ml_get_booter_memory_size() / (1024ULL * 1024 * 1024);
	int y = h / 3;

	platform_line(pline, sizeof(pline));
	draw_header(pline, "system");

	darwin_line(darwin, sizeof(darwin));
	snprintf(line, sizeof(line), "version: %s", darwin);
	fb_text_center(y, 2, PX(220, 225, 230), line);
	y += 34;

	/* "Sat Nov 14 19:16:40 CST 2026" out of "Darwin Kernel Version 22.5.0: <date>; root:..." */
	build = find_text(version, "Version ");
	build = build != NULL ? find_text(build, ": ") : NULL;
	if (build != NULL) {
		char date[72];
		size_t n = 0;

		build += 2;
		while (build[n] != '\0' && build[n] != ';' && n + 1 < sizeof(date)) {
			date[n] = build[n];
			n++;
		}
		date[n] = '\0';
		snprintf(line, sizeof(line), "build: %s", date);
		fb_text_center(y, 2, PX(150, 160, 170), line);
		y += 34;
	}

	if (mem_gb != 0) {
		snprintf(line, sizeof(line), "cpu: %u core%s   |   memory: %llu GB", cores,
		    cores == 1 ? "" : "s", mem_gb);
	} else {
		snprintf(line, sizeof(line), "cpu: %u core%s", cores, cores == 1 ? "" : "s");
	}
	fb_text_center(y, 2, PX(190, 200, 210), line);
	y += 34;
	snprintf(line, sizeof(line), "drivers: %s", hakios_drivers());
	fb_text_center(y, 2, PX(150, 160, 170), line);
	y += 60;
	uptime_text(line, sizeof(line), uptime);
	fb_text_center(y, 3, PX(205, 215, 225), line);

	draw_page_dots(1);
	fb_text_center(h - h / 14, 2, PX(90, 100, 115), "press power to restart");
}

/* ---- page 3: the console's log ------------------------------------------------------------------- */
#define LOG_LINES       36
#define LOG_COLS        78
static void
draw_log_page(__unused uint64_t uptime)
{
	unsigned int h = vinfo.v_height;
	unsigned int avail = log_written > LOG_RING ? LOG_RING : log_written;
	unsigned int start = log_written - avail;
	static char lines[LOG_LINES][LOG_COLS + 1];
	int used = 1, col = 0;
	int y;

	{
		char tag[40];
		snprintf(tag, sizeof(tag), "kernel log (%u chars)", log_written);
		draw_header(NULL, tag);
	}
	memset(lines, 0, sizeof(lines));

	for (unsigned int i = 0; i < avail; i++) {
		char c = log_ring[(start + i) % LOG_RING];
		if (c == '\n') {
			if (used < LOG_LINES) {
				used++;
				col = 0;
			}
			continue;
		}
		if (col >= LOG_COLS) {          /* long lines wrap instead of running off the screen */
			if (used < LOG_LINES) {
				used++;
				col = 0;
			} else {
				continue;
			}
		}
		lines[used - 1][col++] = c;
	}

	{
		int first = used > LOG_LINES ? used - LOG_LINES : 0;
		y = h / 4;
		for (int i = first; i < used; i++) {
			fb_text(20, y, 2, PX(170, 185, 195), lines[i]);
			y += 30;
			if (y > (int)h - 240) {
				break;
			}
		}
	}

	draw_page_dots(2);
	fb_text_center(h - h / 14, 2, PX(90, 100, 115), "press power to restart");
}

/* ---- page 4: boot detail (one line per self-test stage) ------------------------------------------ */
static void
draw_detail_page(uint64_t uptime)
{
	unsigned int w = vinfo.v_width, h = vinfo.v_height;
	static const char *names[] = {
		"system information", "mount writable", "restore var",
		"files", "writable", "memory", "processes",
		"dynamic loader", "devices", "time",
	};
	char line[120], pline[80];
	int y;

	boot_facts_refresh();
	platform_line(pline, sizeof(pline));
	draw_header(pline, "boot detail");

	y = h / 3;
	for (unsigned i = 0; i < 10; i++) {
		int done = (boot_facts.stage_done >> i) & 1;

		snprintf(line, sizeof(line), "S%-2u  %-22s  %s", i + 1, names[i], done ? "ok" : "...");
		fb_text_center(y, 2, done ? PX(0, 220, 140) : PX(120, 130, 145), line);
		y += 32;
	}
	y += 20;
	if (boot_facts.have_summary) {
		snprintf(line, sizeof(line), "%u checks, %u failed", boot_facts.checks, boot_facts.failed);
		fb_text_center(y, 3, boot_facts.failed ? PX(230, 120, 90) : PX(0, 220, 140), line);
		y += 46;
	} else {
		fb_text_center(y, 2, PX(150, 160, 170), "self-tests still running");
		y += 34;
	}
	userland_line(line, sizeof(line));
	fb_text_center(y, 2, PX(190, 200, 210), line);
	y += 32;
	uptime_text(line, sizeof(line), uptime);
	fb_text_center(y, 2, PX(150, 160, 170), line);

	draw_page_dots(3);
	fb_text_center(h - h / 14, 2, PX(90, 100, 115), "press power to restart");
}

static void
draw_page(uint64_t uptime, int page)
{
	switch (page) {
	case 0:
		draw_boot_page(uptime);
		break;
	case 1:
		draw_system_page(uptime);
		break;
	case 2:
		draw_detail_page(uptime);
		break;
	default:
		draw_log_page(uptime);
		break;
	}
}

/* ---- the splash ---------------------------------------------------------------------------------- */
static void
draw_splash(uint64_t uptime)
{
	unsigned int w = vinfo.v_width, h = vinfo.v_height;
	unsigned int bar_w = w - w / 5, bar_x = w / 10, bar_y = h / 2;
	unsigned int progress = 0;
	char line[80];

	fb_fill(0, 0, w, h, PX(8, 12, 18));
	fb_fill(0, 0, w, h / 110, PX(0, 190, 120));

	fb_text_center(h / 4, 8, PX(0, 220, 140), "HakiOS");
	fb_text_center(h / 4 + 20 * 8, 3, PX(200, 210, 220), "OnePlus Ace 7 Pro (PMS110)");
	platform_line(line, sizeof(line));
	fb_text_center(h / 4 + 28 * 8, 2, PX(120, 130, 145), line);

	if (status_after > splash_after) {
		uint64_t done = uptime > splash_after ? uptime - splash_after : 0;
		progress = (unsigned int)(done * bar_w / (status_after - splash_after));
		if (progress > bar_w) {
			progress = bar_w;
		}
	}
	fb_fill(bar_x, bar_y, bar_w, 6, PX(30, 40, 50));
	fb_fill(bar_x, bar_y, progress, 6, PX(0, 210, 130));

	{
		unsigned tick = (unsigned int)(uptime % 4);
		snprintf(line, sizeof(line), "starting HakiOS%s", tick == 1 ? " ." : tick == 2 ? " . ." : tick == 3 ? " . . ." : "");
	}
	fb_text_center(bar_y + 60, 3, PX(170, 180, 190), line);

	for (unsigned i = 0; i < 4; i++) {
		uint32_t c = (i <= uptime % 4) ? PX(0, 210, 130) : PX(30, 40, 50);
		fb_fill(w / 2 - 70 + 40 * i, h - h / 5, 26, 26, c);
	}
}

/* ---- once every half second ---------------------------------------------------------------------- */
static void
status_tick(__unused thread_call_param_t a, __unused thread_call_param_t b)
{
	uint64_t deadline, abstime = 0, ns = 0, uptime;

	clock_get_uptime(&abstime);
	absolutetime_to_nanoseconds(abstime, &ns);
	uptime = ns / NSEC_PER_SEC;

	if (!splash_on && splash_after != 0 && uptime >= splash_after && vinfo.v_baseaddr != 0) {
		splash_on = 1;
		hakios_status_mode = 1;
		printf("hakios: boot splash at %llu s\n", uptime);
	}
	if (!status_page_on && uptime >= status_after && vinfo.v_baseaddr != 0) {
		status_page_on = 1;
		hakios_status_mode = 1;
		printf("hakios: status pages at %llu s\n", uptime);
	}

	if (status_page_on) {
		uint64_t cycle = page_cycle != 0 ? page_cycle : 8;
		draw_frame();
		draw_page(uptime, (int)((uptime - status_after) / cycle) % PAGES);
	} else if (splash_on) {
		draw_splash(uptime);
	}

	clock_interval_to_deadline(500, NSEC_PER_MSEC, &deadline);
	thread_call_enter_delayed(status_call, deadline);
}

static void
status_init(void)
{
	int enabled = 0;
	uint64_t after = 0;

	if (!PE_parse_boot_argn("statuspage", &enabled, sizeof(enabled)) || !enabled) {
		return;
	}
	if (PE_parse_boot_argn("statuspage_at", &after, sizeof(after)) && after >= 5 && after < 600) {
		status_after = after;
	}
	if (PE_parse_boot_argn("splash_at", &after, sizeof(after)) && after < 600) {
		splash_after = after;
	}
	if (PE_parse_boot_argn("page_cycle", &after, sizeof(after)) && after >= 2 && after < 600) {
		page_cycle = after;
	}
	status_call = thread_call_allocate(status_tick, NULL);
	if (status_call == NULL) {
		printf("hakios: no thread call for the screens\n");
		return;
	}
	{
		uint64_t first;
		clock_interval_to_deadline(1, NSEC_PER_SEC, &first);
		thread_call_enter_delayed(status_call, first);
	}
	printf("hakios: screens armed (splash at %llu s, pages at %llu s, cycle %llu s)\n",
	    splash_after, status_after, page_cycle);
}
STARTUP(EARLY_BOOT, STARTUP_RANK_LAST, status_init);


