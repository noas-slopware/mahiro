#ifndef MT_SEARCH_H
#define MT_SEARCH_H
#include <stddef.h>
typedef enum { preorder, postorder, endorder, leaf } VISIT;
void *tsearch(const void *, void **, int (*)(const void *, const void *)), *tfind(const void *, void *const *, int (*)(const void *, const void *)), *tdelete(const void *, void **, int (*)(const void *, const void *));
void twalk(const void *, void (*)(const void *, VISIT, int)); void tdestroy(void *, void (*)(void *));
void *lsearch(const void *, void *, size_t *, size_t, int (*)(const void *, const void *)), *lfind(const void *, const void *, size_t *, size_t, int (*)(const void *, const void *));
#endif
