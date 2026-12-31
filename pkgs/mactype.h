/* For programs on MachTen that write files they got from somewhere: tar, rsync. A Mac file travels as the AppleSingle stream MachTen shows,
   and writing that gives the type and both forks back. But the kernel only remembers the type, and doesn't always write it to the disk.
   chfndr does. */
#include <string.h>
#include <sys/types.h>
#include <sys/mac_stat.h>
#include <sys/time.h>
extern int chfndr (const char *, struct mac_stat *);
/* the Finder info in the first block of a file */
static int mactype_of (const char *b, size_t n, unsigned char *info)
{
  static const unsigned char magic[8] = { 0, 5, 0x16, 0, 0, 2, 0, 0 };
  const unsigned char *p = (const unsigned char *) b;
  if (n < 512 || memcmp (p, magic, 8)) return 0;
  for (int i = 0; i < p[25] && i < 12; i++)
    {
      const unsigned char *e = p + 26 + 12 * i;
      if (!e[0] && !e[1] && !e[2] && e[3] == 9 && !e[4] && !e[5] && e[6] * 256 + e[7] <= 496) { memcpy (info, p + e[6] * 256 + e[7], 16); return 1; }
    }
  return 0;
}
/* put it on the disk; it can bring an old date back, so that is next */
static void mactype (const char *file, const unsigned char *info, time_t changed)
{
  struct mac_stat m;
  if (mac_stat (file, &m) || !m.st_name[0]) return;
  memcpy (&m.st_FndrInfo, info, 16);
  if (chfndr (file, &m)) return;
  struct timeval t[2] = { { m.st_unix.st_atime, 0 }, { changed ? changed : m.st_unix.st_mtime, 0 } };
  utimes (file, t);
}
