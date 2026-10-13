
#include <time.h>
__attribute__((weak))
time_t time(time_t *tloc) {
    struct timespec ts;
    int res = clock_gettime(CLOCK_REALTIME, &ts);
    if (res < 0)
        return (time_t)-1;
    time_t sec = (time_t)ts.tv_sec;
    if (tloc) *tloc = sec;
    return sec;
}