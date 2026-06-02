PSC Store PCSX-ReARMed Disc-Project Core Source
===============================================

This repository contains the PCSX-ReARMed source tree used for the
disc-project core distributed with PSC Store.

PSC Store release repository:

https://github.com/hampter-mods/pscstore-release

Corresponding PSC Store binary:

`/media/project_eris/opt/retroarch/config/retroarch/cores/pcsx_rearmed_discproject.so`

Purpose
-------

This source is provided so recipients of PSC Store can inspect and rebuild the
disc-project PCSX-ReARMed core that PSC Store distributes for Project Eris /
PS Classic systems.

The disc-project core is based on PCSX-ReARMed and is used by PSC Store for
direct physical-disc playback. It is built with physical CD-ROM support for the
Project Eris / PS Classic environment and includes Alex Free's
libcrypt-patcher integration so compatible LibCrypt-protected games can be
patched locally for preservation purposes while being played directly from
disc.

Building
--------

The PSC-oriented libretro build target is:

```sh
make -f Makefile.libretro platform=project_eris
```

When `platform=project_eris` is used outside the container, the Makefile
defaults to the Docker build path unless `ALLOW_HOST_BUILD=1` is set. The
Docker build environment uses Debian Stretch armhf tooling so the resulting
core remains compatible with the Project Eris / PS Classic runtime
environment.

License
-------

PCSX-ReARMed is licensed under the GNU General Public License. This repository
keeps the upstream PCSX-ReARMed license files, including `COPYING` and
`LICENSE`. PSC Store does not relicense PCSX-ReARMed.

Upstream
--------

Upstream PCSX-ReARMed project:

https://github.com/libretro/pcsx_rearmed

Alex Free libcrypt-patcher project:

https://github.com/alex-free/libcrypt-patcher

The original upstream README continues below.

---

PCSX-ReARMed - yet another PCSX fork
====================================

![CI (Linux)](https://github.com/notaz/pcsx_rearmed/workflows/CI%20(Linux)/badge.svg)

PCSX ReARMed is yet another PCSX fork based on the PCSX-Reloaded project,
which itself contains code from PCSX, PCSX-df and PCSX-Revolution. This
version was originally ARM architecture oriented (hence the name) with
its MIPS->ARM dynamic recompilation and assembly optimizations, but more
recently it targets other architectures too. A fork of this emulator was
used in [PS Classic](https://en.wikipedia.org/wiki/PlayStation_Classic)
(without any coordination or even notification).

## Features
* ARM/ARM64 dynamic recompiler by Ari64
* [lightrec](https://github.com/pcercuei/lightrec/) dynamic recompiler for other architectures
* NEON GPU by Exophase for ARM NEON and x86 SSE2+
* PCSX4ALL GPU by Una-i/senquack for other architectures
* heavily modified P.E.Op.S. SPU
* BIOS HLE emulation (most games run without proprietary BIOS)
* libretro support

