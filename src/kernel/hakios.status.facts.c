/**
 * Parse the boot facts out of the kernel log ring and put them where the status pages can read them.
 * This file is included by hakios.status.c (same translation unit), so it can use its ring buffer and fb_*
 * helpers directly.
 *
 * The userland init prints one line per self-check and a summary:
 *
 *     [ ok ] sysctl: kernel identifies itself
 *     [FAIL] mount the Darwin volume read only
 *     [S1] show_system ok
 *     ...
 *     === 42 checks, 1 failed ===
 *     [FAIL] mount the Darwin volume read only
 *     === init: holding, the log above is the result ===
 *     [S11] alive 37 t=36997 ms
 *
 * so the pages can show what actually happened instead of fixed text.
 */
#define FACTS_MAX_FAILED    6

struct boot_facts {
	int      have_summary;      /* "=== N checks, M failed ===" was seen */
	unsigned checks;
	unsigned failed;
	int      holding;           /* "init: holding" seen */
	int      alive;             /* the last "[S11] alive N t=NNNN ms" */
	long     alive_ms;
	unsigned stage_done;        /* bit (n-1) set for every "[Sn] ... done/ok" seen */
	unsigned stages;            /* how many Sn lines exist (S1..S9 = 9, S10 = 10) */
	char     failed_names[FACTS_MAX_FAILED][72];
	int      failed_shown;
};

static struct boot_facts boot_facts;

/* does `s` start with `pfx`? */
static int
has_prefix(const char *s, const char *pfx)
{
	while (*pfx) {
		if (*s++ != *pfx++) {
			return 0;
		}
	}
	return 1;
}

/* "=== 42 checks, 1 failed ===" -> checks/failed */
static int
parse_summary(const char *s, unsigned *checks, unsigned *failed)
{
	unsigned a = 0, b = 0;
	const char *p = s;

	if (!has_prefix(p, "=== ")) {
		return 0;
	}
	p += 4;
	while (*p >= '0' && *p <= '9') {
		a = a * 10 + (unsigned)(*p++ - '0');
	}
	if (!has_prefix(p, " checks, ")) {
		return 0;
	}
	p += 9;
	while (*p >= '0' && *p <= '9') {
		b = b * 10 + (unsigned)(*p++ - '0');
	}
	if (!has_prefix(p, " failed ===")) {
		return 0;
	}
	*checks = a;
	*failed = b;
	return 1;
}

/* "[S7] test_processes done" -> stage 7 */
static int
parse_stage(const char *s, unsigned *stage)
{
	unsigned n = 0;
	const char *p = s;

	if (!has_prefix(p, "[S")) {
		return 0;
	}
	p += 2;
	if (*p < '0' || *p > '9') {
		return 0;
	}
	while (*p >= '0' && *p <= '9') {
		n = n * 10 + (unsigned)(*p++ - '0');
	}
	if (n == 0 || n > 31) {
		return 0;
	}
	*stage = n;
	return 1;
}

/* "[S11] alive 37 t=36997 ms" -> alive/alive_ms */
static int
parse_alive(const char *s, int *alive, long *ms)
{
	const char *p;
	long a = 0, t = 0;

	if (!has_prefix(s, "[S11] alive ")) {
		return 0;
	}
	p = s + 12;
	while (*p >= '0' && *p <= '9') {
		a = a * 10 + (*p++ - '0');
	}
	if (!has_prefix(p, " t=")) {
		return 0;
	}
	p += 3;
	while (*p >= '0' && *p <= '9') {
		t = t * 10 + (*p++ - '0');
	}
	*alive = (int)a;
	*ms = t;
	return 1;
}

/* a line worth remembering when it is one of the failures the summary repeats */
static int
remember_failure(const char *line)
{
	if (!has_prefix(line, "[FAIL] ")) {
		return 0;
	}
	if (boot_facts.failed_shown >= FACTS_MAX_FAILED) {
		return 1;
	}
	strlcpy(boot_facts.failed_names[boot_facts.failed_shown], line + 7,
	    sizeof(boot_facts.failed_names[0]));
	boot_facts.failed_shown++;
	return 1;
}

/* Re-scan the ring. Called from the page timer, so it always reflects the log even when lines arrived before a
 * page was up. The ring is a linear rotating buffer, so walk it in order from the oldest byte. */
static void
boot_facts_refresh(void)
{
	unsigned avail = log_written > LOG_RING ? LOG_RING : log_written;
	unsigned start = log_written - avail;
	char line[160];
	unsigned n = 0;

	memset(&boot_facts, 0, sizeof(boot_facts));

	for (unsigned i = 0; i < avail; i++) {
		char c = log_ring[(start + i) % LOG_RING];
		if (c == '\n') {
			line[n] = '\0';
			n = 0;
			{
				unsigned stage = 0, checks = 0, failed = 0;
				int alive = 0;
				long ms = 0;
				if (parse_summary(line, &checks, &failed)) {
					boot_facts.have_summary = 1;
					boot_facts.checks = checks;
					boot_facts.failed = failed;
				} else if (has_prefix(line, "=== init: holding")) {
					boot_facts.holding = 1;
				} else if (parse_alive(line, &alive, &ms)) {
					boot_facts.alive = alive;
					boot_facts.alive_ms = ms;
				} else if (parse_stage(line, &stage)) {
					if (stage <= 31) {
						boot_facts.stage_done |= 1u << (stage - 1);
					}
					if (stage > boot_facts.stages) {
						boot_facts.stages = stage;
					}
				} else {
					remember_failure(line);
				}
			}
			continue;
		}
		if (n + 1 < sizeof(line) && (c == '\t' || (c >= 32 && c < 127))) {
			line[n++] = c;
		}
	}
}
