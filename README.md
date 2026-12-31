# machten

New programs for Power MachTen 4.1.4, Tenon's 4.4BSD that runs inside Mac OS 9 on a PowerPC Mac. bash 5.3, Python 3.15, GCC 16 that runs on the Mac itself, git over https, the GNU tools, Tcl/Tk, OpenSSL, a UTF-8 terminal, and `mihari`, a package manager for all of it. The kernel, the C library and the X server are still Tenon's.

It picks up where [Floodgap's MachTen pages](http://www.floodgap.com/retrotech/machten/base.html) stop ("you are stuck with gcc 2.8.1").

## Install
You need Power MachTen 4.1.4, about 1.1 GB on the Mac disk, and a second machine for the download.

1. Get [`machten-kit.tar`](https://github.com/noas-slopware/machten/releases/download/packages/machten-kit.tar), unpack it, and make a secret next to `setup`. MachTen has nothing random of its own, so the first bit has to come from elsewhere:

		head -c 32 /dev/urandom > dist/seed

2. Bring the folder over in binary mode (if the upload stops halfway, start it again: that's Tenon's bug, `sh setup net` fixes it for next time), and run this in it, in MachTen, as root:

		sh setup

3. Open a new window.

| | |
|---|---|
| `sh setup` | install or update |
| `sh setup undo` | put everything back that was changed |
| `sh setup user NAME` | another user gets the settings too |
| `sh setup net` | fix Tenon's OTSocketLib, see below |
| `sh setup net undo` | put Tenon's own back |

**Where things go**, the same way Floodgap does it:

- `/usr/bin` and the rest of `/usr`: perl, make, OpenSSL and zlib. They replace Tenon's. The originals are kept in `/usr/local/var/original`.
- `/usr/local`: everything else. `/` is too small for it, so `/usr/local` gets a disk file of its own (`LOCAL_FFS`, 1 GB, next to MachTen). Whatever was in `/usr/local` is copied there first, and the old folder stays untouched underneath.

`/bin/sh`, everybody's login shell and MachTen's own gcc 2.8.1 stay. Tenon's `PATH` has `/usr/local/bin` first, so typing `gcc`, `ls` or `bash` gets you the new one.

## mihari

	mihari update
	mihari search editor
	mihari install tcltk
	mihari upgrade
	mihari remove tcltk
	mihari owns /usr/bin/perl
	mihari check

Packages come from this repository's [release](https://github.com/noas-slopware/machten/releases/tag/packages) over https. Checksums are checked before anything changes, every file is written under a new name and read back before it takes its place, and what a package replaced comes back when you remove the package. Named after Mihari Oyama from *Onimai*, who also tests things on others without asking.

## What there is
| | version | | |
|---|---|---|---|
| `base` | 2026.12-2 |  | Settings, UTF-8 locales, CA certificates, network fix |
| `bash` | 5.3.20 |  | GNU shell |
| `binutils` | 2.46 |  | Assembler, linker, ar, nm, objdump |
| `bzip2` | 1.0.8 |  | bzip2 |
| `carl` | 2.2 |  | Tiny TLS downloader from Crypto Ancienne (doesn't check certificates) |
| `coreutils` | 9.13 |  | GNU ls, cat, date, sort... (cp, mv, install as gcp, gmv, ginstall) |
| `curl` | 8.24.0 |  | Downloads, checks certificates |
| `dash` | 0.5.13.6 |  | Small, quick POSIX shell |
| `diffutils` | 3.12 |  | diff, cmp, sdiff, diff3 |
| `dropbear` | 2026.95 |  | ssh server and client, scp and sftp server |
| `findutils` | 4.11.0 |  | find, xargs, locate |
| `gawk` | 5.4.2 |  | GNU awk |
| `gcc` | 16.1.0 |  | C and C++ compiler that runs on the Mac (C23, C++26) |
| `git` | 2.56.1 |  | Version control, over ssh and https |
| `grep` | 3.12 |  | GNU grep |
| `gzip` | 1.15 |  | GNU gzip |
| `httpi` | 1.7.2 |  | Small web server in Perl, set up with its own configure script |
| `hyfetch` | 1.99.0 |  | System info in pride colours, knows MachTen |
| `infozip` | 6.0 |  | zip 3.0 and unzip 6.0, with Debian's fixes |
| `less` | 710 |  | Pager |
| `libs` | 2026.12 |  | libpng 1.6.50, jpeg 9f and mbedTLS 3.6.8, to build against |
| `lynx` | 2.9.3 |  | Web browser for the terminal |
| `make` | 4.4.1 | `/usr` | GNU make |
| `mihari` | 1.0-1 |  | This package manager |
| `mosaic` | 2.7ck13 |  | NCSA Mosaic with https, PNG and JPEG (X) |
| `nano` | 9.4 |  | Small editor |
| `ncurses` | 6.6 |  | Terminal descriptions, tput, tic, and the library |
| `openssl` | 3.5.10 | `/usr` | TLS and crypto: the openssl program and libraries |
| `patch` | 2.8 |  | GNU patch |
| `perl` | 5.6.2 | `/usr` | Perl |
| `python` | 3.15.3 |  | Python, no threads |
| `sed` | 4.10 |  | GNU sed |
| `tar` | 1.35 |  | GNU tar, called gtar (drops Mac resource forks) |
| `tcltk` | 8.6.19 |  | Tcl and Tk (tclsh, wish) |
| `tcsh` | 6.24.16 |  | The C shell, with history and completion |
| `vim` | 9.2.1629 |  | Vi improved |
| `xterm` | 415 |  | Terminal for X: UTF-8, 256 colours, Korean and Japanese |
| `xz` | 5.8.5 |  | xz and lzma |
| `zlib` | 1.4 | `/usr` | Compression library |

The ones marked `/usr` replace Tenon's own, the rest go to `/usr/local`.

And what there isn't:

| | |
|---|---|
| cp, mv, install and tar from GNU | they lose the Mac half of a file (the resource fork), so they are called `gcp`, `gmv`, `ginstall` and `gtar`, and Tenon's stay |
| OpenSSH | Dropbear does its job, only `sftp-server` is from OpenSSH |
| egd, prngd | not needed, the programs keep a secret of their own (`/etc/dropbear/seed`) |
| HTTPi | comes with its own configure script (`/usr/local/share/httpi`), nothing is switched on for you |
| SOCKS5, Arena, busybox | not done |
| Python threads, sqlite3, tkinter | MachTen has no threads worth the name, the other two are not done |
| dlopen | everything is static |

## UTF-8 and X
- Tenon's libc can do UTF-8, it just came without a locale file. `pkgs/locale` makes one (`en_US`, `ko_KR` and `ja_JP.UTF-8`), and `LC_CTYPE` is set to `en_US.UTF-8`. Tenon's X library gets the same names for its own `en_US.utf`.
- The Delete key is Backspace in every X program (`etc/Xmodmap`).
- The arrow keys are arrow keys. Tenon's X uses them as mouse buttons; now that's Option+left (middle) and Option+right (right button).
- Start X from the console window (Cmd-T). `startX` over ssh hangs the Mac, with or without this kit.

## What Tenon got wrong in OTSocketLib
All three are fixed by `tenon-fixes/fix-otsocketlib`, which patches your own copy. Only the change is in here, not Tenon's code.

1. **Lost bytes.** `soreceive` takes data off the receive queue without holding off the network side (BSD does that with `splnet`). Data arriving at the wrong moment is dropped. ssh notices, plain ftp and http don't.
2. **Uploads that stop for good.** If the "data arrived" event comes while the process is inside `OTRcv`, the handler's own `OTRcv` fails, the event is gone and nobody reads again.
3. **Lost connections.** When several callers wait, a new socket gets the last one on the list, but the first is the one taken off. So the same caller is accepted again and again, Mac OS says "bad sequence", and the rest hang. The loop that fills the list also wrote them all into one slot. In a test with 100 connections in bursts of 5, Tenon's library lost 64 and the fixed one none.

The fix counts from the next start of MachTen.

## Things that freeze the whole Mac
There is no memory protection between MachTen and Mac OS.

- A program that arrived incomplete. Compare checksums before running it, and replace files under a new name.
- Running out of stack. Give programs a bigger one (`-Wl,--stack,N`). This GCC looks at the biggest function and asks for more by itself.
- `lwarx` and `stwcx.` on an address that is not a multiple of 4, which MachTen's 2-byte struct packing makes easy. This GCC's atomics avoid it.
- Writing through a null pointer, for example MachTen's own `realpath(x, NULL)`.

## Odd things in MachTen
- `sh -c 'cmd' name a b` puts `name` in `$1`. git gets dash for that reason.
- `sh` runs `cd d; prog &` as one background job. Put the `cd` on its own line.
- Setting SO_KEEPALIVE before `connect`, or an address longer than 16 bytes, breaks `connect`. `compat/` handles both.
- A program with more than about 5 MB of variables doesn't start ("I/O error"). Mac OS puts them into MachTen's own application heap, and everything that runs shares it. Programs made with this GCC don't have that limit: `mtpef` packs big data behind the code, and the program moves it into ordinary memory when it starts.
- Tenon's `scanf` writes 4 bytes for `%llu` and `%zu` and doesn't know `%hhd`, its `strtod` doesn't know `inf`, `nan` or `0x1p4`, and its `printf` is just as old. `compat/` has new ones, so programs made with this GCC have them.
- Named pipes can hang. A process waiting in `open` for the other side goes back to sleep if that side has already written and left, and a `read` interrupted by a signal forgets that the pipe has ended. This bash gets around both, so `while read x; do ...; done < <(cmd)` works, and it ends the ones nobody reads. Only `exec cmd <(...)` and `cmd <(...) &` can leave one behind, because no shell stays around to clean up. Ordinary pipes are fine.
- `rlim_t` is a 32-bit long. There is no `/dev/zero`.
- "I/O error" when starting a program is the loader: `dmesg` says why.

## Building it yourself
Everything is cross-built on Linux. You need gcc, make, bison, flex, texinfo, rsync, Perl and Python 3.11 or newer, and one thing that can't be in here: `/usr/include`, `/usr/lib`, `/usr/macppc` and `/usr/X11R6` from your own MachTen, in `~/.cache/g4-machten/cross/sysroot` (`$MT_WORK` moves all of that elsewhere).

	./build-all.sh		download, build the compiler, then every package
	kit/pack.sh		cut the packages and make the kit in $MT_WORK/dist

- `toolchain/` the GCC 16.1 and binutils patches (on top of [Retro68](https://github.com/autc04/Retro68)'s), and `mtpef`, which turns XCOFF into MachTen's programs
- `compat/` what programs expect and MachTen's libc lacks, partly from musl
- `pkgs/` one build script per package, and `packages.toml`, which file belongs to which
- `pkgman/` mihari
- `kit/` the installer

The compiler is C17 and C++20 unless told otherwise (`-std=c23`, `-std=c++26`), because most source for a machine like this is old. In the emulator a small C program takes 11 seconds, nearly all of it for loading the 30 MB compiler, and C++ with `<format>` a minute. Limits: no threads, no LTO, no structs by value between Tenon's libraries and GCC 16 code unless their size is a multiple of 4.

What was written for this repository is under the GPL, version 3 or later ([LICENSE](LICENSE)). `compat/musl` is MIT ([COPYRIGHT](compat/musl/COPYRIGHT)). Patches and the programs themselves keep the licence of their project. The sources are the unchanged upstream releases listed with checksums in `pkgs/sources.txt`, plus the patches in here. Nothing of Tenon's is included.
