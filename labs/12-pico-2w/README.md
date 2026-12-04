# Raspberry Pi Pico 2 W (Lab by Gabe Berger)

*(RP2350, Hazard3 RISC-V, and PIO. Builds on [Max Cura's CS240LX Pico 2 lab](https://github.com/dddrrreee/cs240lx-25spr/tree/main/labs/17-pico-2).)*

In this lab, we'll be getting started with the Raspberry Pi Pico 2 W. It's a dual-mode processor, which basically means that it has both ARM and RISC-V CPUs that we can decide to use. For this lab, we'll be using the RISC-V one, which is called the Hazard3, along with the RP2350's Programmable I/O (PIO) blocks.

> Quick aside on terminology:
>  - the Pico 2 W is the board (RP2350A + 4 MB flash + CYW43439 Wi-Fi/BT chip)
>  - it has an RP2350 SoC; this is similar to the BCM2835 on the normal pis
>  - the RP2350 has a pair of Hazard3 RISC-V CPUs (equivalent to the ARM1176JZF-S on the normal pis)
>  - the RP2350 also has three PIO blocks (`PIO0`, `PIO1`, `PIO2`), each with 32 words of 16-bit instruction memory and 4 tiny state machines for cycle-accurate bit-banging in hardware

All that being said, the RP2350 is a pretty different thing from the BCM2835; it's much more on the microcontroller end of the spectrum than the BCM2835. The BCM2835 is designed as an application processor: you can use it in a desktop and it'll work fine; this is in fact the intended use (or was, at least). Therefore, it has the trappings of such a processor: lots of RAM, it boots from an SD card, has a cache system, page tables, etc.

The RP2350 is not built for this. It has 520 KB (!!) of SRAM, which is much less than the 512 MB available on the Pi Zero, has no caches, no page tables (only a considerably simpler PMP), and is designed to boot from 4 MB of onboard flash.

Flashing onboard flash works like a pseudo-flash-drive: when you boot the Pico while holding `BOOTSEL`, it mounts as a drive and accepts a `.uf2` file. To keep things simple and stick to our normal `pi-install` workflow, your Pico 2 W comes pre-flashed with `bin/okboot.uf2` (a UART bootloader that speaks the `pi-install` protocol over `UART0`).

A few RP2350 / Pico 2 W quirks before you start:
- Peripherals start held in reset and have to be released in `RESETS.RESET` (and polled in `RESETS.RESET_DONE`) before you touch them. `okboot` already releases `IO_BANK0`, `PADS_BANK0`, and `UART0`, so you only need to do this for `PIO0/1/2` in Part 3.
- Unlike BCM2835's single `GPFSEL`, RP2350 splits GPIO across three blocks: `IO_BANK0` for pin muxing, `PADS_BANK0` for pad control (pads boot isolated with `ISO = 1`), and `SIO` for direction and reading/writing pins.
- On the regular Pico 2, `GP25` is an onboard LED. On the Pico 2 W, `GP25` is wired to the CYW43439 wireless chip's SPI CS, not an LED. Don't drive `GP25` as a test pin; we'll use a `GP4 <-> GP5` jumper wire instead.

Rough outline of the lab:
1. `0-hello/`: sanity check that the toolchain and `pi-install` work.
2. `1-gpio/`: write a bare-metal RP2350 GPIO driver and test it with `GP4 <-> GP5` loopback.
3. `2-riscv-jit/`: circle back to dynamic code gen from CS240LX on Hazard3 (`rv32i.h`, JIT hello, and a JIT interrupt dispatcher timed with `mcycle`).
4. `3-pio/`: write a minimal PIO driver (`pio.c`), run warmup / addition / UART TX PIO programs, then build a PIO encoder (`jit-pio.h`) to assemble and run `addition` and `uart_tx` with zero hardcoded hex.

## Getting the toolchain

You need `riscv64-unknown-elf-gcc` / `ld` / `objcopy` / `objdump`. Even though the prefix is `riscv64`, our Makefiles pass `-march=rv32ima_zicsr -mabi=ilp32` so it emits 32-bit RV32IMA + CSR code for Hazard3.

### macOS
```sh
brew tap riscv-software-src/riscv
brew install riscv-tools
```

### Linux (Ubuntu / Debian)
```sh
sudo apt install gcc-riscv64-unknown-elf
```

## Wiring and clocks

![Pico 2 W pinout](https://www.raspberrypi.com/documentation/microcontrollers/images/pico2w-pinout.svg)

If you have the USB-C carrier board, just plug it in. If you're using a loose USB-UART adapter, wire it up like this:
```text
Pico GP0 (UART0 TX, pin 1) <-> Adapter RX
Pico GP1 (UART0 RX, pin 2) <-> Adapter TX
Pico GND (pin 3)           <-> Adapter GND
```
Run `ls /dev | grep -i usb` to check that the serial device shows up. For Part 1 (and the UART RX extension), also connect 1 jumper wire between `GP4` (pin 6) and `GP5` (pin 7).

Heads up on clocks under `okboot.uf2` (this will matter in Part 3): RP2350 clocks `clk_sys` (CPU + PIO) and `clk_peri` (hardware UART/SPI/I2C) separately. `okboot.uf2` brings up the 12 MHz `XOSC` and 150 MHz `PLL_SYS`, routes `clk_peri` (`CLK_PERI_CTRL`, `0x40010048`) to `PLL_SYS` (150 MHz), and leaves `clk_sys` (`CLK_SYS_CTRL`, `0x4001003c`) on `XOSC` (12 MHz). That's why `uart_init` takes `150'000'000` while PIO `SMx_CLKDIV` has to divide from `PIO_CLK_HZ` (`12'000'000`).

### Reflashing `okboot.uf2` (only if needed)
Your board is already flashed, so you shouldn't need this. If you ever do need to reflash a `.uf2` via `BOOTSEL`, you have to plug into the Pico 2 W's micro-USB port (not the carrier board's USB-C UART port):
1. Unplug the Pico 2 W.
2. Hold down `BOOTSEL`, plug it in via micro-USB, then release `BOOTSEL`.
3. Copy `bin/okboot.uf2` to the mounted `RP2350` drive:
   ```sh
   # macOS
   cp bin/okboot.uf2 /Volumes/RP2350

   # Linux
   sudo mkdir -p /mnt/pico && sudo mount /dev/sda1 /mnt/pico
   sudo cp bin/okboot.uf2 /mnt/pico && sudo umount /mnt/pico
   ```

## Docs

All three PDFs are in `doc/` (all page numbers below are printed page numbers in these exact files):

- `doc/rp2350-datasheet.pdf` (2026-11-19):
  - Ch 3.1.11 (pp. 57-61): SIO GPIO registers (`GPIO_IN` p. 57, `GPIO_OUT_SET/CLR/XOR` pp. 58-59, `GPIO_OE_SET/CLR` pp. 61-62)
  - Ch 3.8 (pp. 290, 302): Hazard3 CSRs (`mcountinhibit` at `0x320` p. 290, `mcycle` p. 302)
  - Ch 7.5.3 (p. 459): `RESETS` register (`RESET_PIO0/1/2`, `RESET_UART0`)
  - Ch 9.4 (p. 540), Ch 9.11.1 (p. 553), Ch 9.11.3 (p. 705): `IO_BANK0` `FUNCSEL` table, `GPIOx_CTRL`, and `PADS_BANK0`
  - Ch 11.4 (pp. 802-814): PIO 16-bit instruction encodings
  - Ch 11.5.1 (p. 814): side-set and delay
  - Ch 11.7 (pp. 847-863): PIO registers (`SMx_CLKDIV` p. 856, `SMx_EXECCTRL` p. 856, `SMx_SHIFTCTRL` p. 857, `SMx_PINCTRL` p. 859)
- `doc/pico-2-w-datasheet.pdf`: Pico 2 W pinout and CYW43439 wiring.
- `doc/riscv-spec.pdf` (2026-12-03 unified Unprivileged + Privileged manual):
  - Vol I, Ch 2.1.2 (p. 28): base instruction formats
  - Vol I, Ch 2.1.5 (p. 33): control transfer (`JAL`/`JALR`)
  - Vol I, Ch 2.1.6 (p. 36): loads and stores (`LW`/`SW`)
  - Vol I, Ch 4.2 (p. 61): `Zicsr`
  - Vol II, Ch 2.2 (p. 669) and Ch 3.1.12 (p. 704): CSR listing and `mcountinhibit`

Also, `riscv64-unknown-elf-objdump -d <target>.elf` is super handy if you ever want to see the exact encodings GCC emits.

## Part 0: Hello (`0-hello/`)

Quick check that the toolchain and serial connection work:
```sh
cd 0-hello
make
```
You should see `hello!` followed by `Done. Rebooting.`

## Part 1: GPIO (`1-gpio/`)

Fill out `1-gpio/gpio.c` using the register structs in `lib/rp2350.h`:
- `IO_BANK0` (Ch 9.4, Ch 9.11.1) for function select
- `PADS_BANK0` (Ch 9.11.3) for pad setup (remember pads boot isolated, so set `IO_BANK0` before clearing isolation)
- `SIO` (Ch 3.1.11) for output enable, set/clear/toggle, and input reads
- Guard pin bounds (`pin > 29` on RP2350A)

With `GP4` jumpered to `GP5`, run `make` in `1-gpio/`. You should see `SUCCESS: GP4 -> GP5 loopback passed (10 trials)`. Once that passes, copy `1-gpio/gpio.c` into `lib/gpio.c` so Part 3 uses your GPIO code.

## Part 2: RV32I Dynamic Code Gen (`2-riscv-jit/`)

RISC-V started as an open ISA project out of UC Berkeley with the goal of keeping the core instruction set tiny and clean. Base RV32I has only 40 unique instructions (with optional modular extensions layered on top, like `M` for multiply/divide, `A` for atomics, and `Zicsr` for CSRs) packed into 6 fixed 32-bit formats (`R`, `I`, `S`, `B`, `U`, `J`). That regularity simplifies CPU design: `rs1`, `rs2`, `rd`, and the immediate sign bit (`bit 31`) stay in the exact same bit positions across formats, so instruction decode and register-file reads share the same hardware paths in parallel (which is also why the `S`-type and `J`-type immediate bits look scrambled in software: they are arranged to keep those hardware wires lined up).

Here we'll circle back and redo two things from the [CS240LX dynamic code generation lab](https://github.com/dddrrreee/cs240lx-26spr/tree/main/labs/1-dynamic-code-gen) (`0-hello` and `1-int-compile`) on Hazard3 so you can appreciate how clean the RV32I instruction format is compared to ARMv6.

### 2a. Encoders (`2-riscv-jit/rv32i.h`)
`riscv_itype` is already there as an example. Fill in `riscv_stype`, `riscv_jtype`, and the 5 wrappers (`riscv_addi`, `riscv_lw`, `riscv_jalr`, `riscv_sw`, `riscv_jal`) from `doc/riscv-spec.pdf` (Vol I Ch 2.1.2, 2.1.5, 2.1.6).

### 2b. JIT Hello (`2-riscv-jit/0-hello/`)
Implement `jit_hello` in `0-hello/hello.c` to emit a trampoline in `code[]` that saves `ra`, calls `fn`, restores `ra`, and returns.

In ARMv6 (from 140e / 240lx), a trampoline was `push {lr}`, `bl fn`, `pop {lr}`, `bx lr` (with the first arg in `r0`). RV32I has no `push`/`pop` instructions (you adjust `sp` with `addi` and save/load `ra` with `sw`/`lw`), requires `sp` to stay 16-byte aligned, and puts the first arg in `a0`. If you want to see how GCC emits a function call and prologue/epilogue, run `make hello.elf && riscv64-unknown-elf-objdump -d hello.elf` (and check the [RISC-V Calling Convention](https://github.com/riscv-non-isa/riscv-elf-psabi-doc/blob/master/riscv-cc.adoc) or `doc/riscv-spec.pdf` Vol I Ch 2.1.5). Run `make` in `2-riscv-jit/0-hello/` and make sure both `hello1` and `printk("hello world\n")` print.

### 2c. Interrupt Dispatcher (`2-riscv-jit/1-int-compile/`)
In `1-int-compile/int-compile.c`:
- Implement `cycle_cnt_init` and `get_cycles`. Note that Hazard3's `mcycle` starts inhibited after reset, so you have to turn it on via `MCOUNTINHIBIT` (RP2350 Ch 3.8, p. 290).
- Implement `int_compile` to emit direct calls to all 8 handlers with no loop or function-pointer lookup, then time 10 calls and compare `generic`, `specialized`, and `JIT`.

## Part 3: PIO and PIO JIT (`3-pio/`)

On most microcontrollers, if you need a protocol the chip doesn't have a dedicated peripheral for (or you run out of UARTs/SPIs), you're stuck bit-banging GPIO from the CPU with fragile busy-wait loops. The RP2350's PIO blocks fix this by giving you tiny, cycle-accurate hardware state machines with a 9-instruction ISA built specifically for shifting bits in and out of pins. By the end of Part 3, you'll replace hardware `UART0` with 4 PIO instructions and assemble both `addition` and `uart_tx` dynamically with your own PIO encoder.

Each PIO block has 32 16-bit instruction slots (`INSTR_MEM0..31`) and 4 state machines (`SM0..3`). To keep things simple, each PIO block here runs one program loaded at slot `0`. (If you later want multiple programs in the same PIO block, you'd track a load offset and add it to every `JMP` target.)

### 3a. PIO Driver (`3-pio/pio.h`, `3-pio/pio.c`)
Fill in the 6 functions in `3-pio/pio.c` (`pio_load_program`, `pio_sm_enable`, `pio_sm_disable`, `pio_sm_init`, `pio_sm_put`, `pio_sm_get`) using RP2350 Ch 11.7.

A couple non-obvious tricks for `pio_sm_init`: toggling `FJOIN_RX` in `SMx_SHIFTCTRL` twice flushes both FIFOs, and writing `0` (`JMP 0`) to `SMx_INSTR` forces the state machine's PC back to slot `0`.

### 3b. Warmup (`3-pio/0-warmup/`)
Encode and run a 3-instruction bit-inverter on `pio0` SM0 using RP2350 Ch 11.4:
```text
0: pull block
1: mov  isr, ~osr
2: push block
```
Set wrap bounds (`0..2`) in `SMx_EXECCTRL`, enable SM0, and run `make` in `3-pio/0-warmup/` to verify `0..15` come back bitwise inverted.

### 3c. Addition (`3-pio/1-addition/`)
Finish `addition_program_init` in `1-addition/addition.c` and run `make` to test the 9-instruction PIO adder.

### 3d. PIO UART TX (`3-pio/2-uart_tx/`)
Here we take over `GP0` from hardware `UART0` with a 4-instruction PIO transmitter running at 8 PIO cycles/bit using 1 optional side-set pin (for start/stop bits):
```text
0: pull block  side 1 [7]  ; idle / stop bit high (8 cycles)
1: set x, 7    side 0 [7]  ; start bit low (8 cycles), 8 data bits
2: out pins, 1             ; shift out 1 bit (LSB first)
3: jmp x--, 2         [6]  ; loop 8 times (1 + 7 = 8 cycles/bit)
```
Fill in `uart_tx_program_init` in `2-uart_tx/uart_tx.c` (Ch 11.7). A few things that can bite you:
- Pre-drive `GP0` high as an output via `SMx_INSTR` (`set pins, 1` and `set pindirs, 1`) before muxing `GP0` to `PIO0`, otherwise the line glitches low and looks like a fake start bit.
- When optional side-set (`SIDE_EN = 1`) is on, `SIDESET_COUNT` includes the enable bit (so 1 pin + 1 opt bit = `2`).
- Compute `SMx_CLKDIV` from `PIO_CLK_HZ` (`12 MHz` under `okboot.uf2`), then restart the SM and clock divider before enabling.

Run `make` in `3-pio/2-uart_tx/` and you should see `Hello, world! (from PIO!)` printed straight to `pi-install` with zero hardware `UART0` calls.

### 3e. PIO JIT (`3-pio/3-jit-pio/`)
Every PIO instruction has the same 16-bit layout (RP2350 Ch 11.4.1):
```text
[15:13] opcode (3 bits)
[12:8]  delay / side-set (5 bits)
[7:5]   arg1 (3 bits)
[4:0]   arg2 (5 bits)
```
In `3-jit-pio/jit-pio.h`, `pio_encode`, `pio_jmp`, and the operand enums are already there. Fill in the delay/side-set modifiers (`pio_delay`, `pio_side`, `pio_opt_side`) and the remaining instruction wrappers (`pio_wait`, `pio_in`, `pio_out`, `pio_push`, `pio_pull`, `pio_mov`, `pio_irq`, `pio_set`, `pio_nop`) from Ch 11.4 and Ch 11.5.1.

Then in `3-jit-pio/jit-pio.c`:
- Fill in `emit_programs()` to populate `addition_program[9]` and `uart_tx_program[4]` using `jit-pio.h` (`check_encoders()` will verify every word matches the known hex).
- Fill in `addition_jit_init` and `uart_tx_jit_init` to load and run both programs on `pio0` SM0 with zero hardcoded hex.
- Run `make` in `3-pio/3-jit-pio/`. You should see `check_encoders` pass, `JIT addition passed (100 trials)!`, and `Hello from PIO JIT UART TX!` printed directly from PIO.

## Extensions

- **PIO UART RX loopback (`3-pio/extensions/uart-tx-rx/`, `GP4 <-> GP5`)**: assemble `uart_tx` onto `pio0` SM0 (`GP4`) and this 6-instruction 8N1 `uart_rx` program onto `pio1` SM0 (`GP5`, `FJOIN_RX = 1`, `IN_SHIFTDIR = 1`, `IN_BASE = 5`), then send a string and an 8-byte back-to-back burst across your jumper wire while printing results over `UART0` (check Ch 11.4.4 for where 8 right-shifted bits land in the 32-bit ISR):
  ```text
  0: wait 0 pin 0        ; wait for start bit falling edge
  1: set  x, 7      [10] ; delay 1.5 bit periods to center of bit 0
  2: in   pins, 1        ; sample 1 bit (shifts right into ISR MSB)
  3: jmp  x--, 2    [6]  ; loop 8 times (8 cycles/bit)
  4: push block          ; push byte to RX FIFO
  5: wait 1 pin 0        ; wait for stop bit high before next frame
  ```
- **Full PIO serial console (`GP0` + `GP1`)**: route `GP0` to `PIO0` SM0 (`uart_tx`) and `GP1` to `PIO1` SM0 (`uart_rx`), dropping hardware `UART0` completely, and talk to it over `screen` or `socat` (`pi-install` only reads `GP0` and doesn't forward keyboard input to `GP1`).
- **Multi-program PIO loader**: add an instruction-memory allocator and `JMP` target relocation to `pio_load_program` so `uart_tx` and `uart_rx` share `PIO0` (SM0 + SM1) instead of splitting across `PIO0` and `PIO1`.
- **Boot directly from flash**: build a bootable `.uf2` with an RP2350 `IMAGE_DEF` block loop (Ch 5.5, Ch 5.9, and Erratum RP2350-E10) so you don't need `okboot.uf2` (see [Part 3 of Max's lab](https://github.com/dddrrreee/cs240lx-25spr/tree/main/labs/17-pico-2#part-3-bootrom) for a walkthrough).

*Note: AI assistance was used to help draft this README, set up starter scaffolding, and clean up parts of the code; all lab code was verified on Pico 2 W hardware.*
