_Head:
  adr   x1, _Payload    /* Set _Entry address */
  b     _Start          /* Jump to the real code */

#if REQUIRES_KERNEL_HEADER == 1
_StackBase:
  .quad FD_BASE         /* Text Offset */

_StackSize:
  .quad FD_SIZE         /* Image Size */
  .quad 0               /* Flags */
  .quad 0               /* Reserved */
  .quad 0               /* Reserved */
  .quad 0               /* Reserved */
  .ascii "ARM\x64"      /* ARM64 Magic */
  .long 0               /* Reserved */
#endif

_Start:
  bl    _ArmReset       /* Clean D-cache to DDR, disable MMU and caches */
  mov   x4, x1
  ldr   x5, =FD_BASE
  cmp   x4, x5
  beq   _Entry
  ldr   x6,  =FD_SIZE

_CopyLoop:
  ldp   x2, x3, [x4], #16
  stp   x2, x3, [x5], #16
  subs  x6, x6, #16
  b.ne  _CopyLoop

#ifdef PAYLOAD_BASE
  /* x4 now points just past the FD: an optional "XNUP" payload may follow */
  ldr   w2, [x4]
  movz  w3, #0x4E58
  movk  w3, #0x5055, lsl #16
  cmp   w2, w3
  b.ne  _NoPayload
  ldr   w6, [x4, #4]    /* Payload Size */
  add   x6, x6, #23     /* Header + Round Up to 16 */
  and   x6, x6, #~15
  movz  x5, #(PAYLOAD_BASE >> 16), lsl #16

_PayloadLoop:
  ldp   x2, x3, [x4], #16
  stp   x2, x3, [x5], #16
  subs  x6, x6, #16
  b.ne  _PayloadLoop

_NoPayload:
#endif
  ldr   x5, =FD_BASE

_Entry:
  br    x5

_Dead:
  b     _Dead

/*
  Clean & invalidate D-cache by set/way, then disable MMU/caches at EL1.
  Safe to call even if MMU is already off.
*/
_ArmReset:
  dsb   sy
  mrs   x0, clidr_el1
  lsr   x3, x0, #23
  and   x3, x3, #0x7            /* LoC */
  cbz   x3, 3f
  mov   x10, #0
2:
  add   x9, x10, x10, lsl #1
  lsr   x11, x0, x9
  and   x11, x11, #0x7
  cbz   x11, 1f
  msr   csselr_el1, x10
  isb
  mrs   x2, ccsidr_el1
  and   w4, w2, #7
  add   w4, w4, #4              /* line size shift */
  lsr   w5, w2, #3
  and   w5, w5, #0x3ff          /* max way */
  clz   w7, w5
  lsr   w6, w2, #13
  and   w6, w6, #0x7fff         /* max set */
8:
  mov   x8, x5
9:
  lsl   x12, x8, x7
  lsl   x13, x6, x4
  add   x12, x12, x13
  dc    cisw, x12
  subs  x8, x8, #1
  b.ge  9b
  subs  x6, x6, #1
  b.ge  8b
1:
  add   x10, x10, #1
  cmp   x10, x3
  b.ne  2b
3:
  msr   csselr_el1, xzr
  dsb   sy
  isb
  mrs   x0, sctlr_el1
  bic   x0, x0, #1              /* M   */
  bic   x0, x0, #(1 << 2)       /* C   */
  bic   x0, x0, #(1 << 12)      /* I   */
  msr   sctlr_el1, x0
  isb
  tlbi  vmalle1
  dsb   sy
  isb
  ret

.text
.align 4

_Payload:
