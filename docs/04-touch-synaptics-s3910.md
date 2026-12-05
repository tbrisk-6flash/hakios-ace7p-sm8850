# Touch screen plan: Synaptics S3910 on SPI

Hardware (from the device tree, all values checked against the vendor DTB):

| item | value |
|---|---|
| chip | `compatible = "synaptics-s3910"`, TCM/SPI-HBP protocol |
| SPI bus | `spi@1a80000` = QUP4 serial engine 0, SE regs `0x1a80000`, QUP wrapper `0x1ac0000` |
| pins | MISO gpio48 / MOSI gpio49 / CLK gpio50 / CS gpio51 (`qup4_se0_l0..l3`) |
| IRQ | TLMM gpio158 (polled, as the Redwood driver does) |
| reset | TLMM gpio159 |
| supplies | 1.8 V PMH0101 LDO4 (RPMh resource `L4B_E0`), 2.8 V PMH0110 GPIO9 |
| SPI clock | 10 MHz, display coords 1264 x 2780 |

Status: the read-only probe (`src/kernel/hakios.synaptics.c`, boot arg `touchscreen=1 touch_probe=1..3`)
answers reachability first. Stage 1 (TLMM read) already fails with `900E` from both kernel and loader, so the
driver is parked until `docs/03-peripheral-access-limits.md` is solved.
