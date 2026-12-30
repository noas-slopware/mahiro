#ifndef MT_FEATURES_H
#define MT_FEATURES_H
#define hidden
#define weak
#define weak_alias(old, new) extern int mt_unused
typedef int locale_t;
typedef double double_t;
typedef float float_t;
#define __lctrans_cur(s) (s)
#define __tm_gmtoff tm_gmtoff
#define __tm_zone tm_zone
#define __getopt_msg mt_getopt_msg
void mt_getopt_msg(const char *, const char *, const char *, __SIZE_TYPE__);
#endif
