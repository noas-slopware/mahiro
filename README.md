# Newer programs for Power MachTen 4.1.4

Cross-built with GCC 16 for Tenon's 4.4BSD on Mac OS 9. Everything lands in `/opt/saner`, on its own disk image. Tenon's programs stay as they are.

| What | Version |
|---|---|
| curl (mbedTLS 3.6.8, checks certificates) | 8.24.0, with Mozilla's CA list |
| git, with ssh and https | 2.56.1 |
| Dropbear: server, `dbclient`, `dropbearkey`, sftp server | 2026.95 |
| Perl | 5.6.2 |
| xterm (UTF-8, 256 colours, Korean and Japanese) | 415 |
| Mosaic-CK (https through curl, certificates checked; PNG and JPEG) | 2.7ck13 |
| tcsh, dash, less, nano, vim, carl (doesn't check certificates, curl does) | 6.24.16, 0.5.13.6, 710, 9.4, 9.2.1629, 2.2 |

## Install, in MachTen, as root
Copy `dist/` over, then in it:

	sh setup			install or update
	sh setup undo [NAME]		put the changed files back
	sh setup user NAME		let another user have them (again after an update)
	sh setup net			fix Tenon's OTSocketLib (see below)
	sh setup net undo		put Tenon's own back

It needs the older kit's random seed (`/etc/dropbear/seed`). It makes a 500 MB file next to MachTen (`OPT_FFS`), mounts it on `/opt`, checks every program before anything can run it, and saves each file it changes in `~/before-saner2`. If `/opt` ever fails to mount, login still works with Tenon's programs.

## UTF-8 and X
- Tenon's libc can do UTF-8, it just came without a locale file. `pkgs/locale` makes one (`en_US`, `ko_KR` and `ja_JP.UTF-8`), and `LC_CTYPE` is set to `en_US.UTF-8`. Tenon's X library gets the same names for its own `en_US.utf`. The files are in `/opt/saner/share`, found through `PATH_LOCALE` and `XLOCALEDIR`. Tenon's programs only use it if they ask for a locale, so its `ls` still shows `?` for Korean names in a window.
- The Delete key is Backspace in every X program (`etc/Xmodmap`).
- The arrow keys are arrow keys. Tenon's X uses them as mouse buttons; now that's Option+left (middle) and Option+right (right button).
- Start X from the console window (Cmd-T). `startX` over ssh hangs the Mac, with or without this kit.

## What Tenon got wrong in OTSocketLib
All three are fixed by `tenon-fixes/fix-otsocketlib`, which patches your own copy. Only the change is in here, not Tenon's code.

1. **Lost bytes.** `soreceive` takes data off the receive queue without holding off the network side (BSD does that with `splnet`). Data arriving at the wrong moment is dropped. ssh notices, plain ftp and http don't.
2. **Uploads that stop for good.** If the "data arrived" event comes while the process is inside `OTRcv`, the handler's own `OTRcv` fails, the event is gone and nobody reads again.
3. **Lost connections.** When several callers wait, a new socket gets the last one on the list, but the first is the one taken off. So the same caller is accepted again and again, Mac OS says "bad sequence", and the rest hang. The loop that fills the list also wrote them all into one slot. In a test with 100 connections in bursts of 5, Tenon's library lost 64 and the fixed one none.

Dropbear closes the 6th connection from one address that hasn't logged in yet. That is its normal limit.

The fix counts from the next start of MachTen.

## Things that freeze the whole Mac
There is no memory protection between MachTen and Mac OS.

- a program that arrived incomplete: always compare checksums before running it, and replace files under a new name
- running out of stack: give programs a bigger one (`-Wl,--stack,N`)
- writing through a null pointer, for example MachTen's own `realpath(x, NULL)`

## Odd things in MachTen
- `sh -c 'cmd' name a b` puts `name` in `$1`. git gets dash for that reason.
- `sh` runs `cd d; prog &` as one background job. Put the `cd` on its own line.
- Setting SO_KEEPALIVE before `connect`, or an address longer than 16 bytes, breaks `connect`. `compat/` handles both.
- `rlim_t` is a 32-bit long. There is no `/dev/zero`.
- "I/O error" when starting a program is the loader: `dmesg` says why.

## Building
`./build-all.sh` makes everything in `$MT_WORK` (default `~/.cache/g4-machten`), `kit/pack.sh` packs it into `$MT_WORK/dist`. Two things have to be there first:

- `$MT_WORK/cross/sysroot`: `/usr/include`, `/usr/lib`, `/usr/macppc` and `/usr/X11R6` from your own MachTen
- `$MT_WORK/tc`: the compiler from the Retro68 container, see `toolchain/setup.sh`

The sources are downloaded by `fetch.sh`; `pkgs/sources.txt` has every address and checksum.

- `toolchain/` GCC wrapper `mtcc`, linker, a plugin that makes `L"..."` 32 bits wide
- `compat/` what programs expect and MachTen's libc lacks
- `pkgs/` one build script per program
- `kit/` the installer

Limits: no structs by value between Tenon's libraries and GCC 16 code unless their size is a multiple of 4, C++ without exceptions and RTTI.

Each program keeps its own licence. The sources are the unchanged upstream releases plus the patches in `pkgs/`.
