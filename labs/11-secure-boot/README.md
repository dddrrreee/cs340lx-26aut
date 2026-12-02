## "Secure Boot" on the Pi Zero W!

The goal of today's lab is to get secure boot on your pi. If you google this, all the results will tell you that this is not possible on the pi zero, but digging deeper, I found `rpi-open-firmware` [here](https://github.com/librerpi/rpi-open-firmware/blob/master/README.md) which is a reverse engineering effort for the pi's VPU (built a libre option to `bootcode.bin` for example). Digging even deeper, I found this line [here](https://github.com/librerpi/rpi-open-firmware/blob/master/docs/boot-flow-and-secure-boot.md): 

> pi0-pi3 and bcm2711B0T all support hmac-sha1 based signing a 20 byte key exists in ram, and gets XOR'd with a 16 byte key held in OTP(one time programmable) pi0-pi3, the signature must be in a `bootcode.sig` file bcm2711B0T, the 20 byte signature is just appended to the `recovery.bin`

which caught my attention because they seemed to be saying that the pi zero can in fact accomodate some kind of secure boot? There wasn't much more information on the repo or online about this though, which was sad (and in fact some of the details are wrong). But with the power of agents, we reverse engineered how this legacy feature worked from the above sentence, which is quite neat! 



## Overview of the booting sequence and root of trust

The current booting sequence on the pi looks like this:



- The OTP

  There is the One-Time Programmable memory section on the pi. It contains 59 rows of 32 bit words (labelled 8 through 66). The main point is that flipping an OTP bit to 1 is permanent. This is then used to encode actions wanted to be irreversable (and will also be used to store our keys). For example, once we enable secure boot (by flipping bit 0 of row 17), it will be impossible to reverse to the "insecure" setting. Page 5 [here](https://pip-assets.raspberrypi.com/categories/1260-security/documents/RP-003611-WP-3-Using%20the%20One-time%20programmable%20memory%20on%20Raspberry%20Pi%20single%20board%20computers.pdf#page=6) contains a table of some OTP registers on the pi4/5 for reference. Most of the features we will be using are legacy features so the official documentation doesn't mention them.



- Mask ROM

  **What currently happens:** Once the pi powers on, the very first piece of code that runs is the mask ROM (programmed during chip fabrication and cannot be changed) on the VPU. This is very nice! If we manage to get the ROM to check whether the next step is valid (and *that* step to check whether the following is valid, and so on...), we will have established a nice **chain of trust** that can enable us to guarantee that only authorized software will successfully run. The root of this chain of trust will be the hardware itself which is setup in such a way that the mask ROM code always runs first no matter what. The ROM just performs basic setup so it can read the SD card and searches and loads `bootcode.bin` from there. 

  **Changes this lab will make:** Before doing the setup above, the mask ROM will first read the OTP then check whether secure boot is enabled. If it is, it will only execute `bootcode.bin` *if* it came accompanying valid signature in a new file `bootsig.bin`. The secret key used to perform this check is also embedded in the OTP! Specifically, the mask ROM will check:

  ```bootsig.bin ?= HMAC-SHA1(K_ROM, bootcode.bin)``` and abort if it fails. 

  `K_ROM` (ROM key) is a 16-byte key which is constructed from OTP rows 19-27, and `K_FW` (Firmware key) is another 16-byte key stored in rows 36-39. Here the filenames mean their raw contents and `||` is concatenation.

  

- `bootcode.bin` and `start_cd.elf`

  **What currently happens:** The mask ROM has loaded the `bootcode.bin` file from our SD card. This file contains instructions in the native VPU machine instruction set and runs on the VPU itself. Among other things, it will initialize the SDRAM and load `start*.elf` (we use the `start_cd.elf` cut-down variant of the VPU firmware: no codecs, 3D, debug logging support). Then `start_cd.elf` will finish setting up the machine and execute `kernel.img`.

  **Changes this lab will make:** After enabling secure booting, `bootcode.bin` will also check that `start_cd.elf` as long as the matching support file `fixup_cd.dat` come with a valid accompanying signature in a new file `2ndsig.bin`. Then `start_cd.elf` will check that the `config.txt` and `kernel.img` also come with a valid accompanying signature in `3rdsig.bin`. The checks will be:

  ```2ndsig.bin ?= HMAC-SHA1(K_FW, config.txt || start_cd.elf || fixup_cd.dat)```

  ```3rdsig.bin ?= HMAC-SHA1(K_FW, config.txt || config.txt || kernel.img)```. You will notice that `config.txt` appears twice; it is because the firmware reads it twice.

  

- Then if everything went well until now, our beloved `kernel.img` runs at last on the ARM1176! You will notice that this lab authenticates the boot chain through `kernel.img`. It assumes the attacker can replace SD-card files but cannot modify OTP or compromise approved privileged code. Authentication *does not*, on its own, hide the OTP keys from privileged software: an approved UART loader that accepts arbitrary programs can still load an OTP dumper. As an extension, one could imagine authenticating through the UART loader so that even with access to our SD card, the attacker will need an extra key, not stored on the device (maybe using some public key scheme) in order to run programs.



The lab will be divided into four main checkpoints. You should be able to figure out most of what to do from the overview below + the lab code.

- **Checkpoint 1: Read the OTP and plan the key change.** We will dump the OTP using `otp-dump.c` by sending mailbox messages for its contents to the GPU which will enable us to recover the existing keys. These rows already contain factory-programed values, but the OTP bits can only change 0 to 1. Fill out `keygen.c` to plan a new ROM key using only 0-to-1 changes. There are actually two copies of the keys so we will modify both to keep the parity check constant such that we leave row 27 unchanged. We also do something similar for the firmware key. 

- **Checkpoint 2: Make the GPU firmware accept the new key.** `start_cd.elf` currently indepently checks the that the key matches a built-in list and changing the key will make it abort, even if the ROM authentication succeeds. We will implement `patch-start.c` which will remove this check from the binary.

- **Checkpoint 3: Set up the secure boot!** First we will prepare the authentication tags using `sign.c` and `sha1.c/sha1.h` then load the complete boot set into the SD card (patched firmware, ARM image, etc.). Then, we will verify that these still boot normally, and using `otp-program.c`, we will program both keys into the OTP then verify that it worked by reading back. At this point, we will boot again and make sure that everything is fine, then use `otp-enable.c` to set bit `0` in rows 17 and 18, which enable secure booting!

- **Checkpoint 4: Roundtrip testing to make sure everything was done properly.** We will cold-boot an approved image, modify it without updating the tag ==> should reject. Do this for every level (ROM to bootcode, bootcode to GPU firmware, GPU firmware to ARM). The check-off will consist of showing that your SD card works by the another person's doesn't.


