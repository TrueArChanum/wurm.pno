# 🪱 wurm.pno

**Hyper_Wurm** was once the "core" of the whole TOY OS; now it is packaged as a Penetrizzel Native Object (.pno).

A native arcade game. No heavyweight engine. No operating-system dependencies at runtime beyond its host platform.

---

https://github.com/user-attachments/assets/fe1e43a7-00c2-40ec-af34-c9c210f26887

---

<details>
<summary>  💾 About Penetrizzel </summary>

wurm.pno is part of **Penetrizzel**, a self-contained retro-style gaming platform inspired by the MS-DOS floppy disk era.

**No Godot. No Unity. No Unreal. No SDL. Just freestanding C and Assembly.**

Penetrizzel is designed to boot directly from a USB stick, without requiring an HDD or SSD.

### Platform highlights

- **CPU:** 32-bit x86 protected mode
- **Languages:** Freestanding C99 + NASM Assembly
- **Boot:** Legacy BIOS and UEFI
- **Graphics:** VGA Mode X, 320×240, 8-bit framebuffer
- **Sound:** PC Beeper and HDA Audio
- **USB:** xHCI, USB Mouse, Keyboard and Mass Storage
- **Storage:** Flat-Address Storage (FAS)
- **Applications:** PNO (Penetrizzel Native Object)

</details>

### wurm.pno features

<img width="384" height="216" alt="Hyperwurm_Menu" src="https://github.com/user-attachments/assets/c62e5883-d362-4d15-a6db-ee61a204fd57" />

- not a snake, but a wurm.
- V12 powered
- Mouse & Keyboard controls.
- ear-shattering sound effects! //WARNING: i mean it!

---

## 🛠️ Building

The project includes a build script:

bash

```bash
./build_wurm.sh
```

//TODO:
Build instructions:

## run
/emulator ⛧ ./build_wurm.sh 


## This will create this folder + stuff:
/emulator/build ⛧ ls
wurm.elf  wurm.map  wurm.pno  include  obj  unresolved.txt

## "wurm.pno"
is the important file.


## U need to copy this file into the PNO folder of Penetrizzel:
/Penetrizzel/Kernel/PNO ⛧ ls
chess.pno  clown.pno  wurm.pno
//TODO not yet available...

---

<details>
<summary>  ⚠️ Limitations </summary>

Penetrizzel is a work in progress.

- USB support is still experimental and can be unreliable.
- HDA audio support is limited to selected hardware.
- PNO is still evolving; application loading and execution have some hardcoded limitations.
- No multitasking or multithreading.

</details>

---

### License files

- [LICENSE.txt](games/LICENSE.txt)

All original components remain subject to their respective licenses.

---

**Best regards,**

**⛧ ArChanum**
