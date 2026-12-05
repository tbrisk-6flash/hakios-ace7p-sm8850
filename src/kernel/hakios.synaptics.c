/*
 * The touch screen of the OnePlus Ace 7 Pro (PMS110): a Synaptics S3910 on the SPI bus of serial engine
 * QUP4_SE0. Like the redwood driver (hakios.goodix.c) there is no framework in this kernel for clocks, pins,
 * regulators or SPI, so everything is done here by hand, in the order the vendor's Linux driver does it.
 *
 * Phase 1 (this file as it stands): read-only probe. It maps the blocks, reads the touch pins' TLMM
 * configuration and levels, and (touch_probe=2) the serial engine's GENI identification registers and
 * (touch_probe=3) the GCC votes/CBCRs of QUP4. That answers the questions the rest of the driver depends on:
 *   - is the pin controller readable from this boot chain at all,
 *   - did the phone's own UEFI (its SPIDxe) already configure the SPI pins and leave the engine clocked,
 *   - is the clock controller readable (writing it is known to be fatal from this VM: see the ClockDxe
 *     experiments of 2026-11-14).
 * Results go to the kernel log and into the boot status page's extra line (hakios_status_set_extra), so a
 * screenshot of the status page tells us everything.
 *
 * Hardware, from the phone's device tree:
 *   SPI     spi@1a80000 = QUP4 serial engine 0, registers at 0x1A80000 (SE) and 0x1AC0000 (QUP wrapper)
 *           MISO=gpio48, MOSI=gpio49, CLK=gpio50, CS=gpio51 (TLMM functions "qup4_se0_l0..l3")
 *   IRQ     TLMM gpio158, low while the chip has a report to give
 *   reset   TLMM gpio159
 *   2.8 V   PMH0110 GPIO9 (PMIC GPIO), 1.8 V I/O: PMH0101 LDO4 ("L4B_E0" in the command database)
 *   chip    compatible "synaptics-s3910", display coordinates 1264 x 2780
 */
#include <kern/clock.h>
#include <kern/locks.h>
#include <kern/thread.h>
#include <libkern/libkern.h>
#include <mach/mach_types.h>
#include <pexpert/pexpert.h>
#include <sys/hakios.input.h>
#include <sys/systm.h>

extern vm_offset_t ml_io_map(vm_offset_t phys_addr, vm_size_t size);
extern kern_return_t thread_terminate(thread_t thread);
/* the boot status page's free line (bsd/dev/hakios.status.c) */
extern void hakios_status_set_extra(const char *text);

/* ---- hardware map, all from the phone's device tree --------------------------------------------- */
#define TLMM_PHYS               0x0f000000UL    /* qcom,canoe-tlmm */
#define TLMM_SIZE               0x00100000UL
#define QUP_WRAPPER_PHYS        0x1ac0000UL     /* qcom,qupv3_4_geni_se */
#define QUP_WRAPPER_SIZE        0x2000UL
#define SE_PHYS                 0x1a80000UL     /* spi@1a80000 */
#define SE_SIZE                 0x4000UL
#define GCC_PHYS                0x00100000UL
#define GCC_SIZE                0x00060000UL

#define PIN_MISO                48
#define PIN_MOSI                49
#define PIN_CLK                 50
#define PIN_CS                  51
#define PIN_INT                 158             /* low = the chip has a report */
#define PIN_RESET               159             /* high = out of reset */

#define GPIO_CFG(n)             (tlmm + 0x1000UL * (n))        /* [1:0] pull, [5:2] function, [8:6] drive, [9] output */
#define GPIO_IO(n)              (tlmm + 0x1000UL * (n) + 4)    /* bit 0 in, bit 1 out */

/* the serial engine's registers (offsets as in the redwood SPI driver: same GENI generation) */
#define GENI_STATUS             (se + 0x040)    /* bit 0: a command is running */
#define GENI_IF_DISABLE_RO      (se + 0x064)    /* bit 0: no FIFO interface */
#define GENI_FW_REVISION_RO     (se + 0x068)    /* [15:8] protocol: 1 = SPI */
#define SE_HW_PARAM_0           (se + 0xe24)    /* [21:16] FIFO depth in words */

/* GCC: the application processor's vote register and the QUP4 branches' CBCRs (halt bit 31 = off) */
#define GCC_VOTE_QUP4           (gcc + 0x52018)
#define VOTE_WRAP4_M_AHB        (1u << 22)
#define VOTE_WRAP4_S_AHB        (1u << 23)
#define VOTE_WRAP4_CORE         (1u << 24)
#define VOTE_WRAP4_CORE_2X      (1u << 25)
#define VOTE_WRAP4_S0           (1u << 26)
#define GCC_WRAP4_M_AHB_CBCR    (gcc + 0x23548)
#define GCC_WRAP4_S_AHB_CBCR    (gcc + 0x2354c)
#define GCC_WRAP4_CORE_CBCR     (gcc + 0x23550)
#define GCC_WRAP4_CORE_2X_CBCR  (gcc + 0x23564)
#define GCC_WRAP4_S0_CBCR       (gcc + 0xa9004)
#define CLOCK_OFF               (1u << 31)

static vm_offset_t tlmm, se, wrapper, gcc;

static inline uint32_t
rd(vm_offset_t address)
{
	return *(volatile uint32_t *)address;
}

/* ---- the probe ---------------------------------------------------------------------------------- */
static void
probe(uint32_t level)
{
	char line[220];
	unsigned cfg_miso, cfg_mosi, cfg_clk, cfg_cs, cfg_int, cfg_reset;
	unsigned fn_spi;
	bool int_level, reset_level;
	int n;

	tlmm = ml_io_map(TLMM_PHYS, TLMM_SIZE);
	if (tlmm == 0) {
		hakios_status_set_extra("touch: cannot map the pin controller");
		printf("synaptics: cannot map TLMM\n");
		return;
	}
	cfg_miso = rd(GPIO_CFG(PIN_MISO));
	cfg_mosi = rd(GPIO_CFG(PIN_MOSI));
	cfg_clk = rd(GPIO_CFG(PIN_CLK));
	cfg_cs = rd(GPIO_CFG(PIN_CS));
	cfg_int = rd(GPIO_CFG(PIN_INT));
	cfg_reset = rd(GPIO_CFG(PIN_RESET));
	fn_spi = cfg_miso >> 2 & 0x0f;
	int_level = (rd(GPIO_IO(PIN_INT)) & 1) != 0;
	reset_level = (rd(GPIO_IO(PIN_RESET)) & 1) != 0;

	printf("synaptics: pins: spi fn=%u cfg %#x %#x %#x %#x; int cfg=%#x level=%d; reset cfg=%#x level=%d\n",
	    fn_spi, cfg_miso, cfg_mosi, cfg_clk, cfg_cs, cfg_int, int_level, cfg_reset, reset_level);
	n = snprintf(line, sizeof(line), "touch L1: SPI fn=%u, IRQ=%d, RST=%d", fn_spi, int_level, reset_level);

	if (level >= 2) {
		uint32_t rev, if_dis, hw;
		se = ml_io_map(SE_PHYS, SE_SIZE);
		wrapper = ml_io_map(QUP_WRAPPER_PHYS, QUP_WRAPPER_SIZE);
		if (se == 0) {
			strlcat(line, ", SE unmapped", sizeof(line));
		} else {
			rev = rd(GENI_FW_REVISION_RO);
			if_dis = rd(GENI_IF_DISABLE_RO) & 1;
			hw = rd(SE_HW_PARAM_0);
			printf("synaptics: GENI: status=%#x rev=%#x protocol=%u if_disable=%u fifo=%u wrapper=%#x\n",
			    rd(GENI_STATUS), rev, rev >> 8 & 0xff, if_dis, hw >> 16 & 0x3f, wrapper ? rd(wrapper) : 0);
			snprintf(line + strlen(line), sizeof(line) - strlen(line),
			    ", GENI proto=%u fifo=%u", rev >> 8 & 0xff, hw >> 16 & 0x3f);
		}
	}

	if (level >= 3) {
		gcc = ml_io_map(GCC_PHYS, GCC_SIZE);
		if (gcc == 0) {
			strlcat(line, ", GCC unmapped", sizeof(line));
		} else {
			uint32_t vote = rd(GCC_VOTE_QUP4);
			uint32_t m_ahb = rd(GCC_WRAP4_M_AHB_CBCR);
			uint32_t s_ahb = rd(GCC_WRAP4_S_AHB_CBCR);
			uint32_t core = rd(GCC_WRAP4_CORE_CBCR);
			uint32_t s0 = rd(GCC_WRAP4_S0_CBCR);
			printf("synaptics: GCC vote=%#x (m_ahb=%d s_ahb=%d core=%d core2x=%d s0=%d) "
			    "cbcrs m_ahb=%#x s_ahb=%#x core=%#x s0=%#x\n", vote,
			    !!(vote & VOTE_WRAP4_M_AHB), !!(vote & VOTE_WRAP4_S_AHB), !!(vote & VOTE_WRAP4_CORE),
			    !!(vote & VOTE_WRAP4_CORE_2X), !!(vote & VOTE_WRAP4_S0), m_ahb, s_ahb, core, s0);
			snprintf(line + strlen(line), sizeof(line) - strlen(line),
			    ", GCC clk %s", (!(m_ahb & CLOCK_OFF) && !(s0 & CLOCK_OFF)) ? "ON" : "OFF");
		}
	}

	hakios_status_set_extra(line);
	printf("synaptics: %s\n", line);
}

/* The probe runs in a thread, not in hakios_input_init() itself: that runs at EARLY_BOOT, before the kernel
 * can map device memory (the redwood driver maps its blocks in its thread for the same reason). */
static void
synaptics_probe_thread(__unused void *parameter, __unused wait_result_t result)
{
	uint32_t level = (uint32_t)(uintptr_t)parameter;

	delay_for_interval(3000, NSEC_PER_MSEC);        /* let the boot finish: the status page is at 45 s */
	probe(level);
	thread_terminate(current_thread());
}

void
hakios_synaptics_init(void)
{
	uint32_t enabled = 0;
	uint32_t level = 1;
	thread_t thread;

	if (!PE_parse_boot_argn("touchscreen", &enabled, sizeof(enabled)) || !enabled) {
		return;
	}
	if (!PE_parse_boot_argn("touch_probe", &level, sizeof(level))) {
		level = 1;
	}
	if (level > 3) {
		level = 3;
	}
	if (kernel_thread_start(synaptics_probe_thread, (void *)(uintptr_t)level, &thread) == KERN_SUCCESS) {
		thread_deallocate(thread);
	}
}


