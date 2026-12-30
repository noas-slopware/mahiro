#include <sys/types.h>
#include_next <sys/socket.h>
#ifndef MT_SOCKET_H
#define MT_SOCKET_H
#ifndef AF_INET6
#define AF_INET6 28	/* a name only: MachTen speaks IPv4 */
#define PF_INET6 AF_INET6
#endif
#ifndef SHUT_RD
#define SHUT_RD 0
#define SHUT_WR 1
#define SHUT_RDWR 2
#endif
#ifdef __cplusplus
extern "C" {
#endif
#ifndef MT_REAL_SOCKETS	/* see src/socket.c */
int connect(int, const struct sockaddr *, int) __asm__("mt_connect");
int setsockopt(int, int, int, const void *, int) __asm__("mt_setsockopt");
int getsockopt(int, int, int, void *, int *) __asm__("mt_getsockopt");
#endif
int shutdown(int, int);
int sendmsg(int, const struct msghdr *, int);
int recvmsg(int, struct msghdr *, int);
#ifdef __cplusplus
}
#endif
struct sockaddr_storage { unsigned char ss_len, ss_family; char ss_pad[126]; };
#endif
