#include_next <errno.h>
#ifndef MT_ERRNO_H
#define MT_ERRNO_H
#ifndef EILSEQ
#define EILSEQ 180
#endif
#ifndef EOVERFLOW
#define EOVERFLOW 181
#endif
#ifndef ENOTSUP
#define ENOTSUP EOPNOTSUPP
#endif
#ifndef EPROTO
#define EPROTO 182
#endif
#ifndef ECANCELED
#define ECANCELED 183
#endif
#ifndef EBADMSG
#define EBADMSG 184
#endif
#ifndef ENODATA
#define ENODATA 185
#endif
#endif
