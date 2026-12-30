#include <sys/types.h>
#include <netinet/in.h>
#include_next <arpa/inet.h>
#ifndef MT_INET_H
#define MT_INET_H
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
const char *inet_ntop(int, const void *, char *, unsigned); int inet_pton(int, const char *, void *);
#endif
