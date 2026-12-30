#include <sys/types.h>
#include <sys/socket.h>
#include_next <netinet/in.h>
#ifndef MT_IN_H
#define MT_IN_H
typedef unsigned in_addr_t; typedef unsigned short in_port_t;
struct in6_addr { unsigned char s6_addr[16]; };
#ifndef INADDR_LOOPBACK
#define INADDR_LOOPBACK 0x7f000001
#endif
#define INET_ADDRSTRLEN 16
#define INET6_ADDRSTRLEN 46
/* names only, MachTen speaks IPv4 */
struct sockaddr_in6 { unsigned char sin6_len, sin6_family; unsigned short sin6_port; unsigned sin6_flowinfo; struct in6_addr sin6_addr; unsigned sin6_scope_id; };
#endif
