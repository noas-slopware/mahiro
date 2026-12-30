#!/bin/sh
# clean-build.sh DIR: build the committed state from nothing, in a sandbox (bubblewrap) where the folders, the user and the
# machine have boring names, because programs remember where they were built. The packages end up in DIR/work/repo.
# DIR/work/cross/sysroot has to be there, DIR/work/src (the downloads) may be. The other arguments are run instead of the build.
D=$(cd "${1:?where?}" && pwd) || exit 1; shift; cd "$(dirname "$0")" || exit 1
mkdir -p "$D/work"; [ -d "$D/machten" ] || git clone -q . "$D/machten" || exit 1
printf 'builder:x:%s:%s::/mnt:/bin/sh\n' "$(id -u)" "$(id -g)" > "$D/passwd"; printf 'builder:x:%s:\n' "$(id -g)" > "$D/group"
[ $# = 0 ] && set -- sh -c './build-all.sh && kit/pack.sh'
exec bwrap --bind / / --dev /dev --proc /proc --bind "$D" /mnt --ro-bind "$D/passwd" /etc/passwd --ro-bind "$D/group" /etc/group --tmpfs "$HOME" --bind "$D" /mnt \
 --unshare-uts --hostname builder --unshare-pid --die-with-parent --clearenv --setenv PATH /usr/local/bin:/usr/bin:/bin --setenv HOME /mnt --setenv LANG C.UTF-8 --setenv MT_WORK /mnt/work --chdir /mnt/machten "$@"
