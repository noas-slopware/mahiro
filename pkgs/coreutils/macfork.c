/* see macfork.h */
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/mac_stat.h>
#include <sys/time.h>
extern int chfndr (const char *, struct mac_stat *);

static unsigned char data_only[256];

int mf_data (int fd)
{
  if (fd >= 0 && fd < (int) sizeof data_only) data_only[fd] = fcntl (fd, F_RAW_DATAIO, 1) != -1;
  return fd;
}

void mf_size (int fd, struct stat *s)
{
  struct mac_stat m;
  if (S_ISREG (s->st_mode) && fd < (int) sizeof data_only && data_only[fd] && !mac_fstat (fd, &m)) s->st_size = m.st_dsize;
}

void mf_psize (const char *n, struct stat *s)
{
  struct mac_stat m;
  if (S_ISREG (s->st_mode) && !mac_stat (n, &m)) s->st_size = m.st_dsize;
}

off_t mf_end (int fd, off_t o)
{
  struct mac_stat m;
  return fd >= 0 && fd < (int) sizeof data_only && data_only[fd] && !mac_fstat (fd, &m) && S_ISREG (m.st_unix.st_mode) ? m.st_dsize + o : -1;
}

int mf_stream (int fd)
{
  struct mac_stat m;
  return !mac_fstat (fd, &m) && S_ISREG (m.st_unix.st_mode) && m.st_unix.st_size != m.st_dsize;
}

/* The stream carries all this for a file, but not when a plain file replaces one that had a type, and see below. Folders have no
   stream. Only on a Mac disk (the file has a Mac name): on a Unix disk the header stays in the file. */
void mf_info (const char *from, const char *to)
{
  static const struct mac_stat zero;
  struct mac_stat a, b;
  if (mac_stat (from, &a) || mac_stat (to, &b) || !b.st_name[0]) return;
  int dir = S_ISDIR (a.st_unix.st_mode);
  if (dir != !!S_ISDIR (b.st_unix.st_mode)) return;
  if (!a.st_name[0])
    {
      if (dir) return;
      /* MUMM is only what Unix disks call everything of MachTen's. With a header in the file its type is in there, and TO has it now.
         Without one it's just a file */
      if (a.st_mac_creator == 'MUMM' && a.st_unix.st_size != a.st_dsize) a.st_FndrInfo = b.st_FndrInfo;
      else if (a.st_mac_creator == 'MUMM') a.st_mac_mactype = 'BINA';
    }
  if (dir ? !memcmp (&a.st_FndrInfo, &zero.st_FndrInfo, sizeof a.st_FndrInfo) : 0) return;
  if (!dir && a.st_mac_creator == 'MUMM' && a.st_mac_mactype == 'BINA' && !memcmp (&a.st_FndrInfo, &b.st_FndrInfo, 8)) return;
  /* no matter if TO seems to have it already: the kernel remembers the type of a new file for 15 seconds, but doesn't always
     write it to the disk. chfndr does */
  b.st_FndrInfo = a.st_FndrInfo;
  if (chfndr (to, &b) || dir) return;
  struct timeval t[2] = { { b.st_unix.st_atime, 0 }, { b.st_unix.st_mtime, 0 } };  /* it can bring the date before cp's back */
  utimes (to, t);
}
