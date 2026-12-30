#include <math.h>
#include <float.h>
#include <stdint.h>
#include <limits.h>
#define FORCE_EVAL(x) do { volatile double t_ = (x); (void)t_; } while (0)
#define fp_force_eval(x) FORCE_EVAL(x)
