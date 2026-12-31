/* Mac files in coreutils. MachTen shows a file with a resource fork, or with a type of its own, as one AppleSingle stream: a header,
   the resource fork, the data fork. That is right for copying (writing the stream makes both forks again) and wrong for reading:
   wc, sort or md5sum want what's in the file. Tools that read include this header after all others and get the data fork. */
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
int mf_data (int fd);				/* from now on fd reads the data fork; returns fd */
void mf_size (int fd, struct stat *);		/* st_size of such an fd */
void mf_psize (const char *file, struct stat *);
off_t mf_end (int fd, off_t o);			/* what lseek (fd, o, SEEK_END) has to be, as an offset from the start, or -1 */
int mf_stream (int fd);				/* does it read as an AppleSingle stream */
void mf_info (const char *from, const char *to);	/* type, creator, Finder flags and place, of files and folders */

#ifdef MF_READER
# include <fcntl.h>
# include <stdarg.h>
# include <unistd.h>
static inline int mf_open (const char *f, int how, ...)
{
  va_list a; va_start (a, how); int mode = how & O_CREAT ? va_arg (a, int) : 0; va_end (a);
  int fd = open (f, how, mode);
  return fd >= 0 && (how & O_ACCMODE) == O_RDONLY && !MF_READER_ASKS ? mf_data (fd) : fd;
}
static inline FILE *mf_file (FILE *f, const char *how) { if (f && *how == 'r') mf_data (fileno (f)); return f; }
static inline FILE *mf_fopen (const char *n, const char *how) { return mf_file (fopen (n, how), how); }
static inline FILE *mf_freopen (const char *n, const char *how, FILE *f) { return mf_file (freopen (n, how, f), how); }
static inline int mf_fstat (int fd, struct stat *s) { int r = fstat (fd, s); if (!r) mf_size (fd, s); return r; }
static inline int mf_stat (const char *n, struct stat *s) { int r = stat (n, s); if (!r) mf_psize (n, s); return r; }
static inline off_t mf_lseek (int fd, off_t o, int whence)
{
  off_t e = whence == SEEK_END ? mf_end (fd, o) : -1;
  return e >= 0 ? lseek (fd, e, SEEK_SET) : lseek (fd, o, whence);
}
# undef open
# undef fopen
# undef freopen
# undef fstat
# undef lseek
# define open mf_open
# define fopen mf_fopen
# define freopen mf_freopen
# define fstat(fd, s) mf_fstat (fd, s)
# define lseek mf_lseek
# if MF_READER > 1	/* the size of a file by name */
#  undef stat
#  define stat(n, s) mf_stat (n, s)
# endif
# ifndef MF_CAT	/* every main says this once, before it reads anything */
#  define atexit(f) (mf_data (0), atexit (f))
# endif
#endif
