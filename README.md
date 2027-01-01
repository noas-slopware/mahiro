# mahiro

New programs for Power MachTen 4.1.4, Tenon's 4.4BSD that runs inside Mac OS 9 on a PowerPC Mac. bash 5.3, Python 3.15, GCC 16 that runs on the Mac itself, git over https, the GNU tools (and they keep resource forks), rsync, SQLite, NetHack, Tcl/Tk, OpenSSL, a UTF-8 terminal, `mtop`, an X that starts from anywhere, and `mihari`, a package manager for all of it. The kernel, the C library and the X server are still Tenon's.

It picks up where [Floodgap's MachTen pages](http://www.floodgap.com/retrotech/machten/base.html) stop ("you are stuck with gcc 2.8.1").

## Install
You need Power MachTen 4.1.4, about 1.1 GB on the Mac disk, and a second machine for the download.

1. Get [`machten-kit.tar`](https://github.com/noas-slopware/mahiro/releases/download/packages/machten-kit.tar), unpack it, and make a secret next to `setup`. MachTen has nothing random of its own, so the first bit has to come from elsewhere:

		head -c 32 /dev/urandom > dist/seed

2. **Fix the network first.** A big upload can stop halfway with Tenon's OTSocketLib, and when it's dropped or killed after that, MachTen panics and takes the whole Mac with it. So copy only `setup` and `fix-otsocketlib` over, in binary mode, and run this next to them in MachTen, as root:

		sh setup net

	Then restart MachTen.

3. Now bring the whole folder over in binary mode, and run this in it, as root:

		sh setup

4. Open a new window.

| | |
|---|---|
| `sh setup` | install or update |
| `sh setup undo` | put everything back that was changed |
| `sh setup user NAME` | another user gets the settings too |
| `sh setup net` | fix Tenon's OTSocketLib, see below |
| `sh setup libc` | fix Tenon's libc, which can freeze the Mac, see below |
| `sh setup kernel` | fix five parts of Tenon's kernel, start X from anywhere, and get a real `/dev/random`, see below |
| `sh setup net undo`, `sh setup libc undo`, `sh setup kernel undo` | put Tenon's own back |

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

If `mihari upgrade` says there isn't enough room in `/usr`, run `mihari upgrade mihari` first. Version 1.0 counted files that don't change.

Packages come from this repository's [release](https://github.com/noas-slopware/mahiro/releases/tag/packages) over https. Checksums are checked before anything changes, every file is written under a new name and read back before it takes its place, and what a package replaced comes back when you remove the package. Named after Mihari Oyama from *Onimai*, who also tests things on others without asking.

## What there is
| | version | | |
|---|---|---|---|
| `base` | 2026.12 |  | Settings, UTF-8 locales, CA certificates, fixes for Tenon's libraries |
| `bash` | 5.3.20 |  | GNU shell |
| `binutils` | 2.46 |  | Assembler, linker, ar, nm, objdump |
| `bison` | 3.8.2 |  | Makes parsers |
| `bzip2` | 1.0.8 |  | bzip2 |
| `carl` | 2.2 |  | Tiny TLS downloader from Crypto Ancienne (doesn't check certificates) |
| `coreutils` | 9.13 |  | GNU ls, cp, mv, cat, sort... that know Mac files: cp keeps forks and types, sort reads what's in the file |
| `curl` | 8.24.0 |  | Downloads, checks certificates |
| `dash` | 0.5.13.6 |  | Small, quick POSIX shell |
| `diffutils` | 3.12 |  | diff, cmp, sdiff, diff3 |
| `dropbear` | 2026.95 |  | ssh server and client, scp and sftp server |
| `file` | 5.48 |  | Tells what a file is by looking into it |
| `findutils` | 4.11.0 |  | find, xargs, locate |
| `flex` | 2.7.20 |  | Makes scanners |
| `gawk` | 5.4.2 |  | GNU awk |
| `gcc` | 16.1.0 |  | C and C++ compiler that runs on the Mac (C23, C++26) |
| `git` | 2.56.1 |  | Version control, over ssh and https |
| `grep` | 3.12 |  | GNU grep |
| `gzip` | 1.15 |  | GNU gzip |
| `httpi` | 1.7.2 |  | Small web server in Perl, set up with its own configure script |
| `hyfetch` | 1.99.0 |  | System info in pride colours, knows MachTen |
| `infozip` | 6.0 |  | zip 3.0 and unzip 6.0, with Debian's fixes |
| `jq` | 1.8.2 |  | Takes JSON apart on the command line |
| `less` | 710 |  | Pager |
| `libs` | 2026.12 |  | libpng 1.6.50, jpeg 9f and mbedTLS 3.6.8, to build against |
| `lua` | 5.5.1 |  | Small scripting language |
| `lynx` | 2.9.3 |  | Web browser for the terminal |
| `m4` | 1.4.21 |  | GNU m4, bison and flex use it |
| `macfile` | 1.0 |  | Type, creator and resource fork of Mac files: so a copied .sit opens in StuffIt, and BinHex, MacBinary, StuffIt in and out |
| `make` | 4.4.1 | `/usr` | GNU make |
| `mihari` | 1.2 |  | This package manager |
| `mosaic` | 2.7ck13 |  | NCSA Mosaic with https, PNG and JPEG (X) |
| `mtop` | 1.0 |  | top for both halves of the Mac: MachTen's processes and Mac OS's applications, memory, disks |
| `nano` | 9.4 |  | Small editor |
| `ncurses` | 6.6 |  | Terminal descriptions, tput, tic, and the library |
| `nethack` | 5.0.0 |  | The dungeon. Everybody's saves are in their own ~/.nethack |
| `openssl` | 3.5.10 | `/usr` | TLS and crypto: the openssl program and libraries |
| `patch` | 2.8 |  | GNU patch |
| `perl` | 5.6.2 | `/usr` | Perl |
| `python` | 3.15.3 |  | Python with sqlite3, no threads |
| `rsync` | 3.5.3 |  | Copies only what changed, here or over ssh |
| `screen` | 5.0.4 |  | Several terminals in one, and they stay when you leave |
| `sed` | 4.10 |  | GNU sed |
| `sqlite` | 3.55.0 |  | SQL database in a file, sqlite3 and the library |
| `startx` | 1.0 | `/usr` | Starts Tenon's X server from any window or over ssh, not only with Cmd-T |
| `tar` | 1.35 |  | GNU tar, keeps resource forks and types |
| `tcltk` | 8.6.19 |  | Tcl and Tk (tclsh, wish) |
| `tcsh` | 6.24.16 |  | The C shell, with history and completion |
| `tree` | 2.3.2 |  | Folders as a tree |
| `vim` | 9.2.1629 |  | Vi improved |
| `wget` | 1.25.0 |  | Downloads, whole sites too, checks certificates |
| `xterm` | 415 |  | Terminal for X: UTF-8, 256 colours, Korean and Japanese |
| `xz` | 5.8.5 |  | xz and lzma |
| `zlib` | 1.4 | `/usr` | Compression library |
| `zstd` | 1.6.0 |  | Quick compression, .zst |

The ones marked `/usr` replace Tenon's own, the rest go to `/usr/local`.

And what there isn't:

| | |
|---|---|
| OpenSSH | Dropbear does its job, only `sftp-server` is from OpenSSH |
| egd, prngd | not needed: `sh setup kernel` adds `/dev/random`, and without it the programs keep a secret of their own (`/etc/dropbear/seed`) |
| HTTPi | comes with its own configure script (`/usr/local/share/httpi`), nothing is switched on for you |
| SOCKS5, Arena, busybox | not done |
| Python threads, tkinter | MachTen has no threads worth the name, tkinter is not done |
| Autoconf, Automake | the new ones need a newer Perl than 5.6 |
| StuffIt X, unpacking Compact Pro | not done |
| dlopen | everything is static |

## mtop
Like `top` or `btop`, for the whole Mac: what MachTen runs and what Mac OS runs in one list, with processor time and memory, and above it the processor and its last minutes, the Mac's memory, MachTen's own, and the disks. `c` `m` `p` `n` sort, `/` filters, `k` ends a process, `-d 5` looks every 5 seconds, and `mtop -b` prints the list once without a screen.

It took under one percent of the processor in the emulator. Other programs here look at files for this or start `ps`. `mtop` makes one system call and then reads the kernel's memory, because in MachTen anybody can. There is no network meter: this kernel has no list of network interfaces, so there is nothing to read (Tenon's `netstat -i` fails on it too).

## Mac files
A StuffIt or BinHex file that came over scp or ftp is only bytes: no type, no creator, and the Finder doesn't know what to do with it. `macfile` looks into the file and writes what's missing.

	macfile fix app.sit photo.jpg		now they open with a double click
	macfile app.sit				type, creator, size of both forks, and what it is
	macfile set -t APPL -c MOSS Navigator	set them yourself
	macfile set -r Navigator.rsrc Navigator	put in a resource fork from a file
	macfile hqx Navigator			pack both forks for the way out (or bin, for MacBinary)
	macfile x app.sit.hqx			unpack BinHex, MacBinary and StuffIt (up to 7) in MachTen
	macfile l app.sit			only list

`cp`, `mv`, `install`, `tar` and `rsync` keep the resource fork, type and creator, on Mac disks and on MachTen's. Tar files and copies on another system hold such a file as AppleSingle, because that is what MachTen shows to every program: a header, the resource fork, then the data. So `gzip`, `grep` or `scp` see the header too, once a file has a type. `cat`, `md5sum`, `sort` and the other readers in `coreutils` here give you what's in the data fork, and `macfile set -t BINA -c MUMM file` makes a file plain again.

## UTF-8 and X
- Tenon's libc can do UTF-8, it just came without a locale file. `pkgs/locale` makes one (`en_US`, `ko_KR` and `ja_JP.UTF-8`), and `LC_CTYPE` is set to `en_US.UTF-8`. Tenon's X library gets the same names for its own `en_US.utf`.
- The Delete key is Backspace in every X program (`etc/Xmodmap`).
- The arrow keys are arrow keys. Tenon's X uses them as mouse buttons; now that's Option+left (middle) and Option+right (right button).
- `startx` works everywhere: in a MachTen window, over ssh, and with nobody logged in on the Mac. Before, only Cmd-T did, and `startX` from anywhere else froze the whole Mac. It needs `sh setup kernel`, and says so without it.

## What Tenon got wrong in OTSocketLib
All four are fixed by `tenon-fixes/fix-otsocketlib`, which patches your own copy. Only the change is in here, not Tenon's code.

1. **Lost bytes.** `soreceive` takes data off the receive queue without holding off the network side (BSD does that with `splnet`). Data arriving at the wrong moment is dropped. ssh notices, plain ftp and http don't.
2. **Uploads that stop for good.** If the "data arrived" event comes while the process is inside `OTRcv`, the handler's own `OTRcv` fails, the event is gone and nobody reads again.
3. **Lost connections.** When several callers wait, a new socket gets the last one on the list, but the first is the one taken off. So the same caller is accepted again and again, Mac OS says "bad sequence", and the rest hang. The loop that fills the list also wrote them all into one slot. In a test with 100 connections in bursts of 5, Tenon's library lost 64 and the fixed one none.
4. **Descriptors sent over a socket** (`SCM_RIGHTS`). `sbappendcontrol` is an empty function, `sendmsg` labels the data as something the receiver doesn't look for, and then frees it twice. The descriptor and the bytes sent with it are gone, and the receiver waits forever. The part in the kernel that takes such a descriptor in has never worked either, so this needs `sh setup kernel` as well. With `net` alone the receiver gets an error.

## What Tenon got wrong in libc
`malloc` takes everything over 128 KB straight from the system, and `free` gives it back there at once. After a `fork` both processes have the same addresses. When both free such a block, it is given back twice, and in between the system may have handed it to a program that is just starting. That program finds its libc full of zeros, jumps to address 0, and the whole Mac stands still.

It takes one program that does this and another one starting at the wrong moment. rsync does it every time (both sides free the file list), and with a few pipelines next to it the Mac froze within a minute. A 20-line C program with one `malloc`, one `fork` and two `free`s does it too.

`tenon-fixes/fix-libc` patches your own copy: `fork` turns the big blocks off for both sides, and one from before it becomes ordinary heap when it's freed. Programs that never fork work as before. The rsync in here is safe without the fix as well, but anything else that forks isn't, Tenon's own programs included.

The fixes count from the next start of MachTen. `sh setup libc` leaves Tenon's file on the Mac disk as `MachTen_Folder:old libc-yp`. If MachTen ever doesn't start, drag it back into `Tenon Application Libraries` as `libc-yp`.

## What Tenon got wrong in the kernel
`sh setup kernel` patches your own copies of `UnixLib`, `UnixServLib`, `MachLib`, `FFSLib` and the application `MachTen` itself. The sources are in `tenon-fixes/kernel`, `tenon-fixes/fix-kernel` is the script made from them. `test.c` next to them has about a hundred checks.

- **Creating something in a directory that is already removed** froze the whole Mac: an endless loop in the kernel. `mkdir x; cd x; rmdir ../x; touch y` was enough. Now it's an error, the way it should be.
- **Old disk contents in new files.** Make a file on the Mac disk longer without writing all of it, and the gap had whatever was on the disk there before, deleted files included. Now it has zeros.
- **Floating point register 31** came back wrong after every signal handler.
- **`select`** with a closed descriptor slept forever instead of saying so, and with no descriptors at all it returned garbage at once.
- **Named pipes** slept forever if the other side came and went quickly, if you read again after the end, and said "end" with data still in them.
- **Hanging up** a terminal only told the shell. Now the job in the foreground gets SIGHUP too.
- **Closed descriptors** gave made-up error numbers: `read(200, ...)` failed with error 200, and `read(0, ...)` with stdin closed failed with error 0.
- **A program that only computes** and never makes a system call froze the whole Mac until it was done, so an endless loop froze it for good. MachTen can take the processor away from such a program, but that is off, and where it was on it lost registers and didn't know the stack of Mac OS 9. It works now, see below for how to switch it on.
- **Passing descriptors** over a socket (`SCM_RIGHTS`) ended in a kernel panic, once OTSocketLib was fixed enough to get that far.
- **X that wasn't started with Cmd-T froze the whole Mac.** The server asks MachTen for a window. Only the window manager's own X got one that worked: for any other, MachTen had it start a second X in that window, and with nobody logged in the window had no terminal at all. The first movement of the mouse then went to a terminal at address 0. Now the server gets its window, and the window goes when the server does, even after `kill -9`. The `X` in `startx` then hands that window's terminal to Tenon's server, and looks if there is one running already, because two at once would share the screen.
- There is a **`/dev/random`** and a `/dev/urandom` (the same thing), and a `/dev/zero`. ChaCha20 in the kernel, stirred with the clock at every read and write. The seed comes from `/etc/dropbear/seed` at every start, which is replaced first. `saner-random` in `/etc/rc` does that. The programs here use it if it's there. Then other users don't need a seed of their own either.

**Switching it on:** MachTen takes turns with computing programs only if the name of the application ends in `.preempt`. The one in `MachTen_Folder` is just an alias, the real one is with the libraries:

	cd "/MachTen_Folder/Tenon Libraries/Tenon Kernel Libraries"
	mv MachTen MachTen.preempt

`mv` says "No such file or directory" there although it did rename it: MachTen reports an error for a file that is in use. It counts from the next start, and the aliases still find it. Only do this after `sh setup kernel`. A program can be interrupted in its own code but not in the middle of a function of Tenon's libc, so one that never comes out of such a function still freezes everything. It was tested in an emulator with Mac OS 9.2.2, not on a real Mac yet. If something is odd, take the ending away again.

If MachTen ever doesn't start, the old ones are in `MachTen_Folder` as `old UnixLib` and so on (the one without a number is the one that was running at the first change). They go back into `Tenon Kernel Libraries`, without the `old`. The application is changed in place, because aliases follow a file and not its name.

## Things that freeze the whole Mac
There is no memory protection between MachTen and Mac OS.

- Freeing memory from before a `fork` on both sides, see above. `sh setup libc` fixes it.
- A program that arrived incomplete. Compare checksums before running it, and replace files under a new name.
- Running out of stack. Give programs a bigger one (`-Wl,--stack,N`). This GCC looks at the biggest function and asks for more by itself.
- `lwarx` and `stwcx.` on an address that is not a multiple of 4, which MachTen's 2-byte struct packing makes easy. This GCC's atomics avoid it.
- A program that computes for a long time without a system call, see above. `sh setup kernel` and the ending `.preempt` fix it.
- Writing through a null pointer, for example MachTen's own `realpath(x, NULL)`.

## Odd things in MachTen
- `sh -c 'cmd' name a b` puts `name` in `$1`. git gets dash for that reason.
- `sh` runs `cd d; prog &` as one background job. Put the `cd` on its own line.
- Setting SO_KEEPALIVE before `connect`, or an address longer than 16 bytes, breaks `connect`. `compat/` handles both.
- A program with more than about 5 MB of variables doesn't start ("I/O error"). Mac OS puts them into MachTen's own application heap, and everything that runs shares it. Programs made with this GCC don't have that limit: `mtpef` packs big data behind the code, and the program moves it into ordinary memory when it starts.
- Tenon's `scanf` writes 4 bytes for `%llu` and `%zu` and doesn't know `%hhd`, its `strtod` doesn't know `inf`, `nan` or `0x1p4`, and its `printf` is just as old. `compat/` has new ones, so programs made with this GCC have them.
- Named pipes can hang without `sh setup kernel`. A process waiting in `open` for the other side goes back to sleep if that side has already written and left, and a `read` interrupted by a signal forgets that the pipe has ended. This bash gets around both, so `while read x; do ...; done < <(cmd)` works, and it ends the ones nobody reads. Only `exec cmd <(...)` and `cmd <(...) &` can leave one behind, because no shell stays around to clean up. Ordinary pipes are fine.
- The type of a new file is in memory first and doesn't always get to the disk, so a file can be typeless a few seconds later. These `cp`, `mv`, `install`, `tar`, `rsync` and `macfile` set it once more after closing the file.
- `utimes` and `touch` do nothing on a Mac disk. `compat/` has one that works.
- Renaming a Mac file on MachTen's own disk sets its date to now, because the name is also inside the file. `compat/` puts the date back.
- A Mac file that is open can be moved, but not replaced: `mv` over it leaves 178 bytes. And MachTen opens the file `libc-yp` for every program it starts, so without it not even `ls` runs.
- `openpty` hands out the same terminal every time a program calls it, and takes it away from whoever has it. With Tenon's a second window in `screen` ended the first. `compat/` has one that works.
- When a connection drops, only the shell gets SIGHUP. What runs in it reads the end of the file and has to stop by itself. `sh setup kernel` fixes it.
- `//` is the Mac disk. A program that turns `//` into `/` looks in the wrong place.
- MachTen changes processes in system calls. A signal that comes between checking a flag and `select` is the normal case here, and `select` then sleeps to the end.
- `setitimer(ITIMER_VIRTUAL)` never fires. `ITIMER_REAL` does.
- `rlim_t` is a 32-bit long. `/dev/zero` comes with `sh setup kernel`.
- "I/O error" when starting a program is the loader: `dmesg` says why.

## Building it yourself
Everything is cross-built on Linux. You need gcc, make, bison, flex, texinfo, rsync, Perl and Python 3.11 or newer, and one thing that can't be in here: `/usr/include`, `/usr/lib`, `/usr/macppc` and `/usr/X11R6` from your own MachTen, in `~/.cache/g4-machten/cross/sysroot` (`$MT_WORK` moves all of that elsewhere).

	./build-all.sh		download, build the compiler, then every package
	kit/pack.sh		cut the packages and make the kit in $MT_WORK/dist

- `toolchain/` the GCC 16.1 and binutils patches (on top of [Retro68](https://github.com/autc04/Retro68)'s), and `mtpef`, which turns XCOFF into MachTen's programs
- `tenon-fixes/` the fixes for Tenon's libraries. The kernel's are C and assembly in `tenon-fixes/kernel`, and `build.py` there puts them into `fix-kernel` and `fix-otsocketlib`
- `compat/` what programs expect and MachTen's libc lacks, partly from musl
- `pkgs/` one build script per package, and `packages.toml`, which file belongs to which
- `pkgman/` mihari, in C (it was Python at first, and slow)
- `kit/` the installer

The compiler is C17 and C++20 unless told otherwise (`-std=c23`, `-std=c++26`), because most source for a machine like this is old. In the emulator a small C program takes 11 seconds, nearly all of it for loading the 30 MB compiler, and C++ with `<format>` a minute. Limits: no threads, no LTO, no structs by value between Tenon's libraries and GCC 16 code unless their size is a multiple of 4.

What was written for this repository is under the GPL, version 3 or later ([LICENSE](LICENSE)). `compat/musl` is MIT ([COPYRIGHT](compat/musl/COPYRIGHT)). Patches and the programs themselves keep the licence of their project. The sources are the unchanged upstream releases listed with checksums in `pkgs/sources.txt`, plus the patches in here. Nothing of Tenon's is included.
