# machten

New programs for Power MachTen 4.1.4, Tenon's 4.4BSD that runs inside Mac OS 9 on a PowerPC Mac. bash 5.3, Python 3.15, GCC 16 that runs on the Mac itself, git over https, the GNU tools, Tcl/Tk, OpenSSL, a UTF-8 terminal, and `mihari`, a package manager for all of it. Only the kernel is still Tenon's.

It picks up where [Floodgap's MachTen pages](http://www.floodgap.com/retrotech/machten/base.html) stop ("you are stuck with gcc 2.8.1").

## Install
You need Power MachTen 4.1.4, about 1.1 GB on the Mac disk, and a second machine for the download.

1. Get [`machten-kit.tar`](https://github.com/noas-slopware/machten/releases/download/packages/machten-kit.tar), unpack it, and make a secret next to `setup`. MachTen has nothing random of its own, so the first bit has to come from elsewhere:

		head -c 32 /dev/urandom > dist/seed

2. Bring the folder over in binary mode, and run this in it, in MachTen, as root:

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
@TABLE@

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

Limits of the compiler: no structs by value between Tenon's libraries and GCC 16 code unless their size is a multiple of 4.

Each program keeps its own licence. The sources are the unchanged upstream releases listed with checksums in `pkgs/sources.txt`, plus the patches in here. Nothing of Tenon's is included.
