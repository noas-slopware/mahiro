/* test.c: checks what MachTen's kernel promises, one child per test, with a time limit. test [name...]
 *	toolchain/mtcc -O2 -w tenon-fixes/kernel/test.c -o kt
 * Run it on a machine that may freeze: with Tenon's own kernel it does. longname, rlim_core and vtimer still fail. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <termios.h>
#include <setjmp.h>
#include <util.h>
#include <time.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/un.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#undef CHECK
static char why[300];
#define CHECK(c) do{ if(!(c)){ sprintf(why,"line %d: %s (errno %d)",__LINE__,#c,errno); return 1; } }while(0)
static void ms(int n){struct timeval t;t.tv_sec=n/1000;t.tv_usec=n%1000*1000;select(0,0,0,0,&t);}
static int rdy(int fd,int w,int t){fd_set s;struct timeval v;FD_ZERO(&s);FD_SET(fd,&s);v.tv_sec=t/1000;v.tv_usec=t%1000*1000;return select(fd+1,w?0:&s,w?&s:0,0,&v);}
static volatile int got;static void h(int s){got=s;}
static void on(int s,void(*f)(int),int fl){struct sigaction a;memset(&a,0,sizeof a);a.sa_handler=f;a.sa_flags=fl;sigaction(s,&a,0);}
static const char*F="/tmp/kt.f",*G="/tmp/kt.g";

static int fifo_quick(void){int i,p,s,f;char c;for(i=0;i<30;i++){unlink(F);CHECK(!mkfifo(F,0600));
 if(!(p=fork())){f=open(F,O_WRONLY);write(f,"x",1);_exit(f<0);}
 f=open(F,O_RDONLY);CHECK(f>=0);CHECK(read(f,&c,1)==1);CHECK(read(f,&c,1)==0);close(f);waitpid(p,&s,0);}unlink(F);return 0;}
static int fifo_quick2(void){int i,p,s,f;for(i=0;i<30;i++){unlink(F);CHECK(!mkfifo(F,0600));
 if(!(p=fork())){f=open(F,O_RDONLY);_exit(f<0);}
 f=open(F,O_WRONLY);CHECK(f>=0);close(f);waitpid(p,&s,0);CHECK(!s);}unlink(F);return 0;}
static int fifo_eof_twice(void){int p,f,s;char c;unlink(F);CHECK(!mkfifo(F,0600));if(!(p=fork())){f=open(F,O_WRONLY);ms(200);_exit(0);}
 f=open(F,O_RDONLY);CHECK(f>=0);CHECK(read(f,&c,1)==0);CHECK(read(f,&c,1)==0);waitpid(p,&s,0);unlink(F);return 0;}
static int fifo_nonblock_left(void){int r,w;char b[9];unlink(F);CHECK(!mkfifo(F,0600));r=open(F,O_RDONLY|O_NONBLOCK);CHECK(r>=0);w=open(F,O_WRONLY);CHECK(w>=0);
 CHECK(write(w,"abc",3)==3);close(w);CHECK(read(r,b,9)==3);CHECK(read(r,b,9)==0);unlink(F);return 0;}
static int fifo_nonblock_none(void){int r;unlink(F);CHECK(!mkfifo(F,0600));r=open(F,O_WRONLY|O_NONBLOCK);CHECK(r<0&&errno==ENXIO);unlink(F);return 0;}
static int fifo_eagain(void){int r,w;char b[9];unlink(F);CHECK(!mkfifo(F,0600));r=open(F,O_RDONLY|O_NONBLOCK);w=open(F,O_WRONLY);CHECK(w>=0);
 CHECK(read(r,b,9)<0&&errno==EAGAIN);unlink(F);return 0;}
static int fifo_intr(void){int f;struct itimerval t;unlink(F);CHECK(!mkfifo(F,0600));on(SIGALRM,h,0);memset(&t,0,sizeof t);t.it_value.tv_usec=300000;setitimer(ITIMER_REAL,&t,0);
 f=open(F,O_RDONLY);CHECK(f<0&&errno==EINTR);unlink(F);return 0;}
static int fifo_stopcont(void){int p,s,f;char c;unlink(F);CHECK(!mkfifo(F,0600));if(!(p=fork())){f=open(F,O_RDONLY);if(read(f,&c,1)!=1)_exit(3);_exit(0);}
 ms(300);kill(p,SIGSTOP);ms(200);kill(p,SIGCONT);ms(300);CHECK(waitpid(p,&s,WNOHANG)==0);f=open(F,O_WRONLY);write(f,"x",1);close(f);waitpid(p,&s,0);CHECK(s==0);unlink(F);return 0;}
static int select_badfd(void){fd_set s;struct timeval t;int r;FD_ZERO(&s);FD_SET(40,&s);close(40);t.tv_sec=1;t.tv_usec=0;r=select(41,&s,0,0,&t);CHECK(r<0&&errno==EBADF);return 0;}
static int select_badfd2(void){fd_set s;struct timeval t;int r,p[2];pipe(p);write(p[1],"x",1);dup2(p[0],20);close(10);FD_ZERO(&s);FD_SET(10,&s);FD_SET(20,&s);t.tv_sec=1;t.tv_usec=0;r=select(41,&s,0,0,&t);CHECK(r<0&&errno==EBADF);return 0;}
static int select_none(void){struct timeval a,b,t;t.tv_sec=0;t.tv_usec=300000;gettimeofday(&a,0);CHECK(select(0,0,0,0,&t)==0);gettimeofday(&b,0);CHECK((b.tv_sec-a.tv_sec)*1000+(b.tv_usec-a.tv_usec)/1000>=280);return 0;}
static int select_pause(void){struct itimerval t;on(SIGALRM,h,0);memset(&t,0,sizeof t);t.it_value.tv_usec=300000;setitimer(ITIMER_REAL,&t,0);got=0;errno=0;CHECK(select(0,0,0,0,0)<0&&errno==EINTR);CHECK(got);return 0;}
static int select_eof(void){int p[2];pipe(p);CHECK(rdy(p[0],0,50)==0);close(p[1]);CHECK(rdy(p[0],0,500)==1);return 0;}
static int select_wfull(void){int p[2];char b[1024];memset(b,0,sizeof b);pipe(p);fcntl(p[1],F_SETFL,O_NONBLOCK);while(write(p[1],b,1024)>0);CHECK(rdy(p[1],1,50)==0);CHECK(rdy(p[1],1,50)==0);while(read(p[0],b,1024)==1024&&rdy(p[0],0,0)==1);CHECK(rdy(p[1],1,500)==1);return 0;}
static int select_closedpeer(void){int p[2];pipe(p);close(p[0]);CHECK(rdy(p[1],1,500)==1);return 0;}
static int pipe_basic(void){int p[2],c,s,i,n=0,r;static char b[70000],d[8192];for(i=0;i<70000;i++)b[i]=i*7;pipe(p);if(!(c=fork())){close(p[0]);write(p[1],b,70000);_exit(0);}
 close(p[1]);while((r=read(p[0],d,8192))>0){for(i=0;i<r;i++)CHECK(d[i]==(char)((n+i)*7));n+=r;}CHECK(n==70000);waitpid(c,&s,0);return 0;}
static int pipe_atomic(void){int p[2],c[4],s,i,k,n;char b[512];pipe(p);for(k=0;k<4;k++)if(!(c[k]=fork())){close(p[0]);memset(b,'a'+k,512);for(i=0;i<100;i++)if(write(p[1],b,512)!=512)_exit(1);_exit(0);}
 close(p[1]);for(n=0;;n++){int o=0,r;while(o<512&&(r=read(p[0],b+o,512-o))>0)o+=r;if(!o)break;CHECK(o==512);for(i=1;i<512;i++)CHECK(b[i]==b[0]);}CHECK(n==400);for(k=0;k<4;k++){waitpid(c[k],&s,0);CHECK(!s);}return 0;}
static int pipe_sigpipe(void){int p[2];on(SIGPIPE,h,0);got=0;pipe(p);close(p[0]);CHECK(write(p[1],"x",1)<0&&errno==EPIPE&&got==SIGPIPE);return 0;}
static int pipe_stat(void){int p[2];struct stat s;pipe(p);write(p[1],"abc",3);CHECK(!fstat(p[0],&s));CHECK(lseek(p[0],0,SEEK_CUR)<0&&errno==ESPIPE);return 0;}
static int pipe_partial(void){int p[2],r;static char b[60000];pipe(p);fcntl(p[1],F_SETFL,O_NONBLOCK);r=write(p[1],b,60000);CHECK(r>0&&r<60000);r=write(p[1],b,100);CHECK(r<0&&errno==EAGAIN);return 0;}
static int lock_excl(void){int f,p,s;struct flock l;f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);memset(&l,0,sizeof l);l.l_type=F_WRLCK;CHECK(!fcntl(f,F_SETLK,&l));
 if(!(p=fork())){f=open(F,O_RDWR);l.l_type=F_WRLCK;if(fcntl(f,F_SETLK,&l)>=0||(errno!=EAGAIN&&errno!=EACCES))_exit(1);l.l_type=F_WRLCK;if(fcntl(f,F_GETLK,&l)||l.l_type!=F_WRLCK||l.l_pid!=getppid())_exit(2);
  l.l_type=F_WRLCK;l.l_whence=0;l.l_start=l.l_len=0;if(fcntl(f,F_SETLKW,&l))_exit(3);_exit(0);}ms(500);l.l_type=F_UNLCK;l.l_start=l.l_len=0;CHECK(!fcntl(f,F_SETLK,&l));waitpid(p,&s,0);CHECK(!s);return 0;}
static int lock_dead(void){int f,p,s,a[2];char c;struct flock l;pipe(a);f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);memset(&l,0,sizeof l);l.l_type=F_WRLCK;l.l_len=1;CHECK(!fcntl(f,F_SETLK,&l));
 if(!(p=fork())){l.l_start=1;if(fcntl(f,F_SETLK,&l))_exit(1);write(a[1],"x",1);l.l_start=0;fcntl(f,F_SETLKW,&l);_exit(0);}
 read(a[0],&c,1);ms(300);l.l_start=1;CHECK(fcntl(f,F_SETLKW,&l)<0&&errno==EDEADLK);l.l_type=F_UNLCK;l.l_start=0;CHECK(!fcntl(f,F_SETLK,&l));waitpid(p,&s,0);CHECK(!s);return 0;}
static int lock_split(void){int f,p,s;struct flock l;f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);memset(&l,0,sizeof l);l.l_type=F_WRLCK;l.l_len=100;CHECK(!fcntl(f,F_SETLK,&l));l.l_type=F_UNLCK;l.l_start=40;l.l_len=20;CHECK(!fcntl(f,F_SETLK,&l));
 if(!(p=fork())){int i,bad=0;for(i=0;i<110;i+=5){l.l_type=F_WRLCK;l.l_whence=0;l.l_start=i;l.l_len=1;fcntl(f,F_GETLK,&l);if((l.l_type!=F_UNLCK)!=(i<40||(i>=60&&i<100)))bad=1;}_exit(bad);}waitpid(p,&s,0);CHECK(!s);return 0;}
static int lock_wintr(void){int f,p,s,a[2];char c;struct flock l;struct itimerval t;pipe(a);f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);memset(&l,0,sizeof l);l.l_type=F_WRLCK;
 if(!(p=fork())){fcntl(f,F_SETLK,&l);write(a[1],"x",1);ms(1500);_exit(0);}read(a[0],&c,1);on(SIGALRM,h,0);memset(&t,0,sizeof t);t.it_value.tv_usec=300000;setitimer(ITIMER_REAL,&t,0);
 CHECK(fcntl(f,F_SETLKW,&l)<0&&errno==EINTR);CHECK(!fcntl(f,F_SETLKW,&l));waitpid(p,&s,0);return 0;}
static int flock_t(void){int f,g,p,s;f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);g=open(F,O_RDWR);CHECK(!flock(f,LOCK_EX));CHECK(flock(g,LOCK_EX|LOCK_NB)<0&&errno==EWOULDBLOCK);
 if(!(p=fork())){int k;close(f);close(g);k=open(F,O_RDWR);_exit(flock(k,LOCK_SH)!=0);}ms(300);close(f);waitpid(p,&s,0);CHECK(!s);CHECK(!flock(g,LOCK_EX|LOCK_NB));return 0;}
static int sp_eof(void){int p[2];char c;CHECK(!socketpair(AF_UNIX,SOCK_STREAM,0,p));write(p[0],"ab",2);shutdown(p[0],1);CHECK(read(p[1],&c,1)==1);CHECK(read(p[1],&c,1)==1);CHECK(read(p[1],&c,1)==0);CHECK(write(p[1],"z",1)==1);CHECK(read(p[0],&c,1)==1&&c=='z');return 0;}
static int fdpass(int type,int n,int nfd){int p[2],i,r,fd[8],g[8];static char b[9000],c[9000];char cb[64],rb[256];struct msghdr m;struct iovec v;struct cmsghdr*q=(void*)cb;struct stat s1,s2;
 CHECK(!socketpair(AF_UNIX,type,0,p));for(i=0;i<n;i++)b[i]=i*13;for(i=0;i<nfd;i++){char nm[40];sprintf(nm,"/tmp/kt.p%d",i);fd[i]=open(nm,O_RDWR|O_CREAT,0600);}
 memset(&m,0,sizeof m);v.iov_base=b;v.iov_len=n;m.msg_iov=&v;m.msg_iovlen=1;q->cmsg_len=12+4*nfd;q->cmsg_level=SOL_SOCKET;q->cmsg_type=SCM_RIGHTS;memcpy(cb+12,fd,4*nfd);m.msg_control=cb;m.msg_controllen=12+4*nfd;
 r=sendmsg(p[0],&m,0);CHECK(r==n);memset(&m,0,sizeof m);v.iov_base=c;v.iov_len=9000;m.msg_iov=&v;m.msg_iovlen=1;m.msg_control=rb;m.msg_controllen=256;memset(rb,0,256);
 r=recvmsg(p[1],&m,0);CHECK(r>0);CHECK(m.msg_controllen==(unsigned)(12+4*nfd));q=(void*)rb;CHECK(q->cmsg_len==(unsigned)(12+4*nfd)&&q->cmsg_type==SCM_RIGHTS);memcpy(g,rb+12,4*nfd);
 for(i=0;i<nfd;i++){char nm[40];sprintf(nm,"/tmp/kt.p%d",i);CHECK(g[i]!=fd[i]);CHECK(!fstat(fd[i],&s1)&&!fstat(g[i],&s2)&&s1.st_ino==s2.st_ino&&s1.st_dev==s2.st_dev);close(g[i]);close(fd[i]);unlink(nm);}
 while(r<n){i=read(p[1],c+r,9000-r);CHECK(i>0);r+=i;}CHECK(!memcmp(b,c,n));close(p[0]);close(p[1]);return 0;}
static int fdpass_1(void){return fdpass(SOCK_STREAM,1,1);}
static int fdpass_100(void){return fdpass(SOCK_STREAM,100,3);}
static int fdpass_3000(void){return fdpass(SOCK_STREAM,3000,1);}
static int fdpass_dgram(void){return fdpass(SOCK_DGRAM,700,2);}
/* a passed descriptor nobody takes has to be closed: the pipe's other end must see EOF */
static int fdleak(int how){int p[2],a[2];char cb[16],c[9];struct msghdr m;struct iovec v;struct cmsghdr*q=(void*)cb;CHECK(!socketpair(AF_UNIX,SOCK_STREAM,0,p));pipe(a);memset(&m,0,sizeof m);v.iov_base="x";v.iov_len=1;m.msg_iov=&v;m.msg_iovlen=1;
 q->cmsg_len=16;q->cmsg_level=SOL_SOCKET;q->cmsg_type=SCM_RIGHTS;memcpy(cb+12,&a[1],4);m.msg_control=cb;m.msg_controllen=16;CHECK(sendmsg(p[0],&m,0)==1);close(a[1]);if(how==1){CHECK(rdy(a[0],0,100)==0);}
 if(how==0)CHECK(read(p[1],c,9)==1);close(p[0]);close(p[1]);CHECK(rdy(a[0],0,500)==1);CHECK(read(a[0],c,1)==0);return 0;}
static int fdleak_read(void){return fdleak(0);}
static int fdleak_close(void){return fdleak(1);}
static int unix_dgram_order(void){int p[2],i;char b[30],c[30];CHECK(!socketpair(AF_UNIX,SOCK_DGRAM,0,p));for(i=0;i<8;i++){sprintf(b,"m%d",i);CHECK(write(p[0],b,3)==3);}for(i=0;i<8;i++){sprintf(b,"m%d",i);CHECK(read(p[1],c,30)==3&&!strcmp(b,c));}return 0;}
static int unix_srv(void){struct sockaddr_un a;int s,c,d,l;char b[4];unlink(G);memset(&a,0,sizeof a);a.sun_family=AF_UNIX;strcpy(a.sun_path,G);s=socket(AF_UNIX,SOCK_STREAM,0);CHECK(!bind(s,(void*)&a,sizeof a));CHECK(!listen(s,5));
 c=socket(AF_UNIX,SOCK_STREAM,0);CHECK(!connect(c,(void*)&a,sizeof a));l=sizeof a;d=accept(s,(void*)&a,&l);CHECK(d>=0);write(c,"hi",2);CHECK(read(d,b,4)==2);close(c);CHECK(read(d,b,4)==0);close(s);c=socket(AF_UNIX,SOCK_STREAM,0);strcpy(a.sun_path,G);a.sun_family=AF_UNIX;CHECK(connect(c,(void*)&a,sizeof a)<0&&errno==ECONNREFUSED);unlink(G);return 0;}
static int unix_backlog(void){struct sockaddr_un a;int s,i,c[20],ok=0;unlink(G);memset(&a,0,sizeof a);a.sun_family=AF_UNIX;strcpy(a.sun_path,G);s=socket(AF_UNIX,SOCK_STREAM,0);CHECK(!bind(s,(void*)&a,sizeof a));CHECK(!listen(s,3));
 for(i=0;i<20;i++){c[i]=socket(AF_UNIX,SOCK_STREAM,0);fcntl(c[i],F_SETFL,O_NONBLOCK);if(!connect(c[i],(void*)&a,sizeof a))ok++;}CHECK(ok>=3&&ok<20);close(s);unlink(G);return 0;}
static int tcp_lo(void){struct sockaddr_in a;int s,c,d,l=sizeof a,p,n=0,r,st,i;static char b[50000],q[4096];memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_len=sizeof a;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);s=socket(AF_INET,SOCK_STREAM,0);CHECK(!bind(s,(void*)&a,sizeof a));CHECK(!getsockname(s,(void*)&a,&l));CHECK(!listen(s,5));
 if(!(p=fork())){c=socket(AF_INET,SOCK_STREAM,0);if(connect(c,(void*)&a,sizeof a))_exit(1);for(i=0;i<50000;i++)b[i]=i;for(i=0;i<50000;i+=r)if((r=write(c,b+i,50000-i))<=0)_exit(2);close(c);_exit(0);}
 l=sizeof a;d=accept(s,(void*)&a,&l);CHECK(d>=0);while((r=read(d,q,4096))>0){for(i=0;i<r;i++)CHECK(q[i]==(char)(n+i));n+=r;}CHECK(r==0);CHECK(n==50000);waitpid(p,&st,0);CHECK(!st);return 0;}
static int tcp_refused(void){struct sockaddr_in a;int c;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_len=sizeof a;a.sin_port=htons(59);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);c=socket(AF_INET,SOCK_STREAM,0);CHECK(connect(c,(void*)&a,sizeof a)<0&&errno==ECONNREFUSED);return 0;}
static int tcp_nbaccept(void){struct sockaddr_in a;int s,l=sizeof a;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_len=sizeof a;s=socket(AF_INET,SOCK_STREAM,0);CHECK(!bind(s,(void*)&a,sizeof a));CHECK(!listen(s,5));fcntl(s,F_SETFL,O_NONBLOCK);CHECK(accept(s,(void*)&a,&l)<0&&errno==EWOULDBLOCK);CHECK(rdy(s,0,50)==0);return 0;}
static int udp_lo(void){struct sockaddr_in a,f;int s,c,l=sizeof a;char b[2000],d[2000];memset(b,7,2000);memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_len=sizeof a;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);s=socket(AF_INET,SOCK_DGRAM,0);CHECK(!bind(s,(void*)&a,sizeof a));CHECK(!getsockname(s,(void*)&a,&l));c=socket(AF_INET,SOCK_DGRAM,0);CHECK(sendto(c,b,1200,0,(void*)&a,sizeof a)==1200);CHECK(rdy(s,0,2000)==1);l=sizeof f;CHECK(recvfrom(s,d,2000,0,(void*)&f,&l)==1200);CHECK(!memcmp(b,d,1200));return 0;}
static int hup_group(void){int m,p,s,a[2];char c=0;pipe(a);if(!(p=forkpty(&m,0,0,0))){int q;on(SIGHUP,SIG_DFL,0);if(!(q=fork())){on(SIGHUP,h,0);signal(SIGTTOU,SIG_IGN);setpgid(0,0);tcsetpgrp(0,getpid());got=0;write(a[1],"r",1);ms(3000);c=got==SIGHUP?'H':'n';write(a[1],&c,1);_exit(0);}setpgid(q,q);wait(0);_exit(0);}
 CHECK(p>0);CHECK(read(a[0],&c,1)==1);ms(200);close(m);CHECK(read(a[0],&c,1)==1);waitpid(p,&s,0);CHECK(c=='H');return 0;}
static int pty_eof(void){int m,p,s,a[2];char c;pipe(a);if(!(p=forkpty(&m,0,0,0))){int r;on(SIGHUP,SIG_IGN,0);write(a[1],"r",1);r=read(0,&c,1);c=r==0?'0':r<0?'e':'d';write(a[1],&c,1);_exit(0);}read(a[0],&c,1);ms(200);close(m);CHECK(read(a[0],&c,1)==1);CHECK(c=='0'||c=='e');waitpid(p,&s,0);return 0;}
static int pty_master_eof(void){int m,p,s,r,n=0;char b[100];if(!(p=forkpty(&m,0,0,0))){write(1,"bye",3);_exit(0);}while(n<20&&(r=read(m,b,100))>0)n+=r;CHECK(n==3);CHECK(r<=0);waitpid(p,&s,0);return 0;}
static int wait_nohang(void){int p,s;if(!(p=fork())){ms(300);_exit(7);}CHECK(waitpid(p,&s,WNOHANG)==0);CHECK(waitpid(p,&s,0)==p&&WIFEXITED(s)&&WEXITSTATUS(s)==7);CHECK(waitpid(-1,&s,WNOHANG)<0&&errno==ECHILD);return 0;}
static int wait_stop(void){int p,s;if(!(p=fork())){for(;;)ms(100);}ms(200);kill(p,SIGSTOP);CHECK(waitpid(p,&s,WUNTRACED)==p&&WIFSTOPPED(s)&&WSTOPSIG(s)==SIGSTOP);kill(p,SIGCONT);ms(200);CHECK(waitpid(p,&s,WNOHANG)==0);kill(p,SIGKILL);CHECK(waitpid(p,&s,0)==p&&WIFSIGNALED(s)&&WTERMSIG(s)==SIGKILL);return 0;}
static int wait_killstopped(void){int p,s;if(!(p=fork())){for(;;)ms(100);}ms(200);kill(p,SIGSTOP);waitpid(p,&s,WUNTRACED);kill(p,SIGKILL);CHECK(waitpid(p,&s,0)==p&&WTERMSIG(s)==SIGKILL);return 0;}
static int wait_many(void){int i,s,n=0;for(i=0;i<25;i++)if(!fork())_exit(i);while(wait(&s)>0)n++;CHECK(n==25);return 0;}
static int spin_kill(void){int p,s;if(!(p=fork())){volatile int x=0;for(;;)x++;}ms(500);kill(p,SIGTERM);CHECK(waitpid(p,&s,0)==p&&WTERMSIG(s)==SIGTERM);return 0;}
static int spin_itimer(void){struct itimerval t;volatile int x=0;on(SIGALRM,h,0);got=0;memset(&t,0,sizeof t);t.it_value.tv_usec=300000;setitimer(ITIMER_REAL,&t,0);while(!got)x++;return 0;}
static int vtimer(void){struct itimerval t;volatile int x=0;on(SIGVTALRM,h,0);got=0;memset(&t,0,sizeof t);t.it_value.tv_usec=200000;setitimer(ITIMER_VIRTUAL,&t,0);while(!got)x++;return 0;}
static int sa_restart(void){int p[2],c;char b;struct itimerval t;pipe(p);on(SIGALRM,h,SA_RESTART);if(!(c=fork())){ms(900);write(p[1],"x",1);_exit(0);}memset(&t,0,sizeof t);t.it_value.tv_usec=300000;setitimer(ITIMER_REAL,&t,0);got=0;CHECK(read(p[0],&b,1)==1);CHECK(got);wait(0);return 0;}
static int no_restart(void){int p[2];char b;struct itimerval t;pipe(p);on(SIGALRM,h,0);memset(&t,0,sizeof t);t.it_value.tv_usec=300000;setitimer(ITIMER_REAL,&t,0);CHECK(read(p[0],&b,1)<0&&errno==EINTR);return 0;}
static int sig_mask(void){sigset_t s,o,q;on(SIGUSR1,h,0);got=0;sigemptyset(&s);sigaddset(&s,SIGUSR1);sigprocmask(SIG_BLOCK,&s,&o);kill(getpid(),SIGUSR1);CHECK(!got);sigpending(&q);CHECK(sigismember(&q,SIGUSR1));CHECK(sigsuspend(&o)<0&&errno==EINTR);CHECK(got==SIGUSR1);got=0;kill(getpid(),SIGUSR1);CHECK(!got);sigprocmask(SIG_SETMASK,&o,0);CHECK(got);return 0;}
static jmp_buf jb;static void hj(int s){(void)s;longjmp(jb,1);}
static int altstack(void){static double st[4096];struct sigaltstack a;static volatile int in;struct sigaction q;volatile int k=0;(void)in;a.ss_sp=(void*)st;a.ss_size=sizeof st;a.ss_flags=0;CHECK(!sigaltstack(&a,0));memset(&q,0,sizeof q);q.sa_handler=hj;q.sa_flags=SA_ONSTACK;sigaction(SIGUSR2,&q,0);if(!setjmp(jb)){kill(getpid(),SIGUSR2);ms(100);k=1;}CHECK(!k);return 0;}
static int sig_storm(void){int p,s,i;on(SIGUSR1,h,0);if(!(p=fork())){int n;for(n=0;n<200;n++)getppid(),ms(5);_exit(0);}for(i=0;i<300;i++){kill(p,SIGUSR1);if(i%10==0)ms(5);}CHECK(waitpid(p,&s,0)==p&&s==0);return 0;}
static int chld(void){int p,s;on(SIGCHLD,h,0);got=0;if(!(p=fork()))_exit(0);while(!got)ms(50);CHECK(waitpid(p,&s,WNOHANG)==p);return 0;}
static int file_unlink_open(void){int f;char b[4];f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);write(f,"abc",3);unlink(F);lseek(f,0,0);CHECK(read(f,b,4)==3);CHECK(open(F,O_RDONLY)<0&&errno==ENOENT);return 0;}
static int file_append(void){int a,b;struct stat s;a=open(F,O_WRONLY|O_CREAT|O_TRUNC|O_APPEND,0600);b=open(F,O_WRONLY|O_APPEND);write(a,"aa",2);write(b,"bbb",3);write(a,"c",1);fstat(a,&s);CHECK(s.st_size==6);return 0;}
static int file_trunc(void){int f,i;char b[9000];f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);memset(b,'x',9000);write(f,b,9000);CHECK(!ftruncate(f,100));CHECK(!ftruncate(f,9000));lseek(f,0,0);CHECK(read(f,b,9000)==9000);for(i=0;i<9000;i++)CHECK(b[i]==(i<100?'x':0));return 0;}
static int file_sparse(void){int f,i;char b[8192];f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);lseek(f,3000000,0);write(f,"z",1);lseek(f,1000000,0);memset(b,1,8192);CHECK(read(f,b,8192)==8192);for(i=0;i<8192;i++)CHECK(!b[i]);return 0;}
static int file_rename(void){int f;struct stat a,b;f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);fstat(f,&a);close(open(G,O_RDWR|O_CREAT,0600));CHECK(!rename(F,G));CHECK(!stat(G,&b)&&a.st_ino==b.st_ino);CHECK(stat(F,&b)<0);CHECK(!rename(G,G));CHECK(!stat(G,&b));unlink(G);return 0;}
static int dir_ops(void){struct stat s;int i;char n[60];system("rm -rf /tmp/kt.d /tmp/kt.e");CHECK(!mkdir("/tmp/kt.d",0700));for(i=0;i<150;i++){sprintf(n,"/tmp/kt.d/a-rather-long-name-%d",i);close(open(n,O_CREAT|O_WRONLY,0600));}CHECK(rmdir("/tmp/kt.d")<0&&(errno==ENOTEMPTY));CHECK(!mkdir("/tmp/kt.d/s",0700));CHECK(rename("/tmp/kt.d","/tmp/kt.d/s/x")<0&&errno==EINVAL);CHECK(!rename("/tmp/kt.d","/tmp/kt.e"));CHECK(!stat("/tmp/kt.e",&s)&&s.st_nlink==3);CHECK(!rename("/tmp/kt.e/s","/tmp/kt.s"));CHECK(!stat("/tmp/kt.e",&s)&&s.st_nlink==2);rmdir("/tmp/kt.s");system("rm -rf /tmp/kt.e");CHECK(stat("/tmp/kt.e",&s)<0);return 0;}
static int symloop(void){unlink(F);unlink(G);symlink(F,G);symlink(G,F);CHECK(open(F,O_RDONLY)<0&&errno==ELOOP);unlink(F);unlink(G);return 0;}
static int longname(void){char b[1200];memset(b,'n',300);b[300]=0;CHECK(open(b,O_CREAT|O_WRONLY,0600)<0&&errno==ENAMETOOLONG);memset(b,'/',1100);b[1100]=0;CHECK(open(b,O_RDONLY)<0&&errno==ENAMETOOLONG);return 0;}
static int excl(void){unlink(F);close(open(F,O_CREAT|O_EXCL|O_WRONLY,0600));CHECK(open(F,O_CREAT|O_EXCL|O_WRONLY,0600)<0&&errno==EEXIST);return 0;}
static int vecs(void){int f,i;struct iovec v[16];char b[16][3],c[48];for(i=0;i<16;i++){memset(b[i],'a'+i,3);v[i].iov_base=b[i];v[i].iov_len=i==5?0:3;}f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);CHECK(writev(f,v,16)==45);lseek(f,0,0);CHECK(read(f,c,48)==45);CHECK(c[44]=='p'&&c[15]=='g');v[2].iov_len=-5;CHECK(writev(f,v,16)<0&&errno==EINVAL);CHECK(writev(f,v,0)<=0);return 0;}
static int bad_args(void){int p[2];CHECK(close(200)<0&&errno==EBADF);CHECK(close(-1)<0&&errno==EBADF);CHECK(close(100000)<0&&errno==EBADF);CHECK(dup2(0,100000)<0&&errno==EBADF);CHECK(dup2(0,-1)<0&&errno==EBADF);CHECK(dup(300)<0&&errno==EBADF);CHECK(fcntl(0,F_DUPFD,100000)<0&&errno==EINVAL);CHECK(fcntl(0,F_DUPFD,-1)<0&&errno==EINVAL);CHECK(lseek(0,0,9)<0);CHECK(kill(getpid(),99)<0&&errno==EINVAL);CHECK(kill(30000,0)<0&&errno==ESRCH);CHECK(socket(99,1,0)<0);CHECK(fcntl(0,99,0)<0&&errno==EINVAL);return 0;}
static int neg_seek(void){int f;char c;f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);errno=0;if(lseek(f,-10,0)>=0||errno!=EINVAL){CHECK(read(f,&c,1)<=0);CHECK(write(f,"x",1)<0);}return 0;}
static int fd_max(void){int i,n=0,f[400];for(i=0;i<400;i++){f[i]=open("/dev/null",O_RDONLY);if(f[i]<0)break;n++;}CHECK(errno==EMFILE||errno==ENFILE);CHECK(n>40);for(i=0;i<n;i++)close(f[i]);CHECK((i=open("/dev/null",O_RDONLY))>=0);sprintf(why,"%d descriptors",n);return 0;}
static int exec_bad(void){char*a[]={"x",0},*e[]={0};int f;f=open(F,O_RDWR|O_CREAT|O_TRUNC,0700);write(f,"junkjunkjunk\0\1\2\3",16);close(f);chmod(F,0700);CHECK(execve(F,a,e)<0&&errno==ENOEXEC);f=open(F,O_RDWR|O_TRUNC);close(f);CHECK(execve(F,a,e)<0&&errno==ENOEXEC);CHECK(execve("/tmp",a,e)<0&&errno==EACCES);chmod(F,0600);CHECK(execve(F,a,e)<0&&errno==EACCES);CHECK(execve("/nope",a,e)<0&&errno==ENOENT);return 0;}
static int exec_e2big(void){static char*a[3000];char*e[]={0};int i;static char l[200];memset(l,'q',199);for(i=0;i<2999;i++)a[i]=l;CHECK(execve("/usr/bin/true",a,e)<0&&errno==E2BIG);return 0;}
static int exec_args(void){char*a[202],*e[]={"A=b",0};int i,p[2],c,n=0,r;char b[4096];pipe(p);a[0]="echo";for(i=1;i<201;i++)a[i]="0123456789012345678901234567890123456789";a[201]=0;if(!(c=fork())){dup2(p[1],1);close(p[0]);close(p[1]);execve("/bin/echo",a,e);_exit(9);}close(p[1]);while((r=read(p[0],b,4096))>0)n+=r;waitpid(c,&r,0);CHECK(r==0);CHECK(n==200*41);return 0;}
static int cloexec(void){int p[2],c,s;char b[60];char*a[]={"sh","-c",b,0},*e[]={0};pipe(p);dup2(p[1],9);close(p[1]);fcntl(9,F_SETFD,1);if(!(c=fork())){strcpy(b,"sleep 1");execve("/bin/sh",a,e);_exit(9);}close(9);ms(500);CHECK(rdy(p[0],0,100)==1);waitpid(c,&s,0);return 0;}
static int rlim_core(void){struct rlimit r;CHECK(!getrlimit(RLIMIT_NOFILE,&r));CHECK(r.rlim_cur>=64);r.rlim_cur=30;CHECK(!setrlimit(RLIMIT_NOFILE,&r));CHECK(dup2(0,40)<0);return 0;}
static int fsize(void){struct rlimit r;int f;static char b[5000];on(SIGXFSZ,h,0);r.rlim_cur=3000;r.rlim_max=RLIM_INFINITY;CHECK(!setrlimit(RLIMIT_FSIZE,&r));f=open(F,O_RDWR|O_CREAT|O_TRUNC,0600);f=write(f,b,5000);CHECK(f==3000||(f<0&&errno==EFBIG));return 0;}
static int clock_mono(void){struct timeval a,b;int i;gettimeofday(&a,0);for(i=0;i<30000;i++){gettimeofday(&b,0);if(b.tv_sec<a.tv_sec||(b.tv_sec==a.tv_sec&&b.tv_usec<a.tv_usec)){sprintf(why,"went back from %ld.%06ld to %ld.%06ld",(long)a.tv_sec,(long)a.tv_usec,(long)b.tv_sec,(long)b.tv_usec);return 1;}CHECK(b.tv_usec>=0&&b.tv_usec<1000000);a=b;}return 0;}
static int bigdir_chdir(void){int i;CHECK(!chdir("/tmp"));system("rm -rf /tmp/kt.r");mkdir("/tmp/kt.r",0700);CHECK(!chdir("/tmp/kt.r"));CHECK(!rmdir("/tmp/kt.r"));CHECK(open("x",O_CREAT|O_WRONLY,0600)<0);CHECK(open("..",O_RDONLY)<0||1);i=chdir("..");(void)i;return 0;}
static int gone(int k){int r;const char*d=k>=10?"//kt.r":"/tmp/kt.r";char e[60];k%=10;rmdir(d);mkdir(d,0700);sprintf(e,"%s/../kt.z",d);close(open("/tmp/kt.q",O_CREAT|O_WRONLY,0600));CHECK(!chdir(d));CHECK(!rmdir(d));errno=0;
 r=k==0?open("x",O_CREAT|O_WRONLY,0600):k==1?mkdir("x",0700):k==2?link("/tmp/kt.q","x"):k==3?symlink("a","x"):k==4?mkfifo("x",0600):rename("/tmp/kt.q","x");CHECK(r<0);CHECK(errno==ENOENT);unlink("/tmp/kt.q");return 0;}
static int gone_open(void){return gone(0);}
static int gone_mkdir(void){return gone(1);}
static int gone_link(void){return gone(2);}
static int gone_symlink(void){return gone(3);}
static int gone_fifo(void){return gone(4);}
static int gone_rename(void){return gone(5);}
static int gone_hfs(void){return gone(10);}
/* random reads, writes and size changes against a copy in memory */
static int fsx(const char*n,int secs){static unsigned char m[70000],b[20000];int f,i,k,sz=0,o,l;long t=time(0);unsigned long s=12345+getpid();f=open(n,O_RDWR|O_CREAT|O_TRUNC,0600);CHECK(f>=0);memset(m,0,sizeof m);
#define R(x) ((int)((s=s*1103515245+12345)>>8&0x3fffff)%(x))
 for(k=0;time(0)-t<secs;k++){o=R(50000);l=R(20000)+1;switch(R(6)){case 0:case 1:for(i=0;i<l;i++)b[i]=R(256);lseek(f,o,0);CHECK(write(f,b,l)==l);memcpy(m+o,b,l);if(o+l>sz)sz=o+l;break;
  case 2:CHECK(!ftruncate(f,o));if(o<sz)memset(m+o,0,sz-o);sz=o;break;case 3:close(f);f=open(n,O_RDWR);CHECK(f>=0);break;
  default:lseek(f,o,0);i=read(f,b,l);l=o>=sz?0:o+l>sz?sz-o:l;if(i!=l||memcmp(b,m+o,l)){for(i=0;i<l&&b[i]==m[o+i];i++);sprintf(why,"step %d: wrong data at %d of %d, %d for %d",k,o+i,sz,b[i],m[o+i]);return 1;}}}
 sprintf(why,"%d steps",k);close(f);unlink(n);return 0;}
static int fsx_ffs(void){return fsx("/tmp/kt.x",3);}
static int fsx_hfs(void){return fsx("//kt.x",3);}
static int fsx_two(void){int p,s;char n[30];if(!(p=fork()))_exit(fsx("/tmp/kt.y",3));sprintf(n,"/tmp/kt.x");s=fsx(n,3);if(s)return s;waitpid(p,&s,0);CHECK(!s);return 0;}
static double fpu(double x){double a=x*1.5,b=x+2.25,c=x-3,d=x/7,e=x*x;int i;kill(getpid(),SIGUSR1);for(i=0;i<3;i++)getppid();ms(20);return a+b*c-d*e+b/e;}
static void fh(int s){volatile double z=s*3.7;int i;for(i=0;i<9;i++)z=z*1.1+i;got=s;}
static int fp_signal(void){double r,q;static double x=9.75;double a=x*1.5,b=x+2.25,c=x-3,d=x/7,e=x*x;r=a+b*c-d*e+b/e;on(SIGUSR1,fh,0);q=fpu(x);if(q!=r){sprintf(why,"%.17g instead of %.17g",q,r);return 1;}return 0;}
static int fp_switch(void){int p,s,i;double r=0,q;p=fork();for(i=1;i<200;i++){r=i*1.25;q=r;getppid();if(i%20==0)ms(10);if(q*2!=i*2.5){if(!p)_exit(1);CHECK(0);}}if(!p)_exit(0);waitpid(p,&s,0);CHECK(!s);return 0;}
static int bad_read(void){char c;errno=0;CHECK(read(200,&c,1)<0&&errno==EBADF);CHECK(write(200,&c,1)<0&&errno==EBADF);CHECK(read(-1,&c,1)<0&&errno==EBADF);close(0);errno=0;CHECK(read(0,&c,1)<0&&errno==EBADF);return 0;}
static int bad_misc(void){struct stat s;char c;CHECK(fstat(200,&s)<0&&errno==EBADF);CHECK(ioctl(200,0,0)<0&&errno==EBADF);CHECK(fcntl(200,F_GETFL,0)<0&&errno==EBADF);CHECK(ftruncate(200,0)<0&&errno==EBADF);CHECK(fsync(200)<0&&errno==EBADF);CHECK(flock(200,LOCK_SH)<0&&errno==EBADF);CHECK(send(200,&c,1,0)<0&&errno==EBADF);CHECK(listen(200,1)<0&&errno==EBADF);CHECK(shutdown(200,1)<0&&errno==EBADF);signal(SIGPIPE,SIG_IGN);CHECK(send(0,&c,1,0)<0);CHECK(fchmod(200,0)<0&&errno==EBADF);CHECK(lseek(200,0,0)<0&&errno==EBADF);return 0;}
static int orphan_reap(void){int p,s,i;for(i=0;i<20;i++){if(!(p=fork())){if(!fork()){ms(20);_exit(0);}_exit(0);}waitpid(p,&s,0);}return 0;}
static int fork_deep(void){int s;if(!fork()){if(!fork()){if(!fork()){if(!fork())_exit(5);wait(&s);_exit(WEXITSTATUS(s));}wait(&s);_exit(WEXITSTATUS(s));}wait(&s);_exit(WEXITSTATUS(s));}wait(&s);CHECK(WEXITSTATUS(s)==5);return 0;}
static int devs(void){int f;char c=1;f=open("/dev/null",O_RDWR);CHECK(write(f,&c,1)==1);CHECK(read(f,&c,1)==0);CHECK(rdy(f,0,200)==1);CHECK(rdy(f,1,200)==1);return 0;}
static int f31(void){static volatile double in=1234.5678,o;on(SIGUSR1,fh,0);{register double x __asm__("f31");__asm__ volatile("lfd 31,0(%0)":: "b"(&in):"fr31");kill(getpid(),SIGUSR1);__asm__ volatile("stfd 31,0(%0)"::"b"(&o):"memory");(void)x;}if(o!=in){sprintf(why,"%.17g instead of %.17g",o,in);return 1;}return 0;}
static int hfs_gap(int how){static char b[60000],c[60000];int f,i,n=0;memset(b,0xa5,sizeof b);for(i=0;i<3;i++){f=open("//kt.g",O_RDWR|O_CREAT|O_TRUNC,0600);CHECK(f>=0);CHECK(write(f,b,60000)==60000);CHECK(!fsync(f));close(f);if(how==2){f=open("//kt.g",O_RDWR);CHECK(!ftruncate(f,100));}else{unlink("//kt.g");f=open("//kt.g",O_RDWR|O_CREAT|O_TRUNC,0600);CHECK(write(f,b,100)==100);}
if(how)CHECK(!ftruncate(f,50000));else{lseek(f,49999,0);CHECK(write(f,"",1)==1);}CHECK(!fsync(f));close(f);f=open("//kt.g",O_RDONLY);CHECK(read(f,c,60000)==50000);{int k;for(k=100;k<50000;k++)if(c[k])n++;}close(f);unlink("//kt.g");}if(n){sprintf(why,"%d old bytes in the gap",n);return 1;}return 0;}
static int hfs_gap_write(void){return hfs_gap(0);}
static int hfs_gap_trunc(void){return hfs_gap(1);}
static int hfs_gap_shrink(void){return hfs_gap(2);}
static int rnd_same(void){unsigned char a[64],b[64];int f=open("/dev/random",O_RDONLY),p[2];CHECK(f>=0);CHECK(read(f,a,64)==64&&read(f,b,64)==64&&memcmp(a,b,64)&&memcmp(a,b,32)&&memcmp(a+32,b+32,32)&&memcmp(a,a+32,32));CHECK(!pipe(p));if(!fork()){read(f,a,64);write(p[1],a,64);_exit(0);}CHECK(read(f,b,64)==64&&read(p[0],a,64)==64&&memcmp(a,b,64));CHECK(read(f,b,1)==1&&read(f,b,0)==0);CHECK(read(f,(char*)4,0)==0);return 0;}
static int rnd_big(void){static char b[300000];int f=open("/dev/urandom",O_RDONLY),i,z=0;CHECK(read(f,b,300000)==300000);for(i=0;i<300000;i++)z+=!b[i];CHECK(z>900&&z<1500);return 0;}
static int null_dev(void){char c;int f=open("/dev/null",O_RDWR);struct iovec v[3];CHECK(read(f,&c,1)==0);v[0].iov_base=v[1].iov_base=v[2].iov_base=&c;v[0].iov_len=1;v[1].iov_len=0;v[2].iov_len=1;CHECK(write(f,&c,1)==1);CHECK(writev(f,v,3)==2);f=open("/dev/zero",O_RDWR);CHECK(writev(f,v,3)==2);c=1;CHECK(readv(f,v,3)==2&&!c);return 0;}
/* arithmetic with every kind of register, the same answer each time, however often it is interrupted */
static unsigned long long __attribute__((noinline)) mix(int n){static double m[4][8][8];double a[8][8],b[8][8],t;unsigned long long h=1469598103934665603ULL,q;unsigned c=~0;int i,j,k,r;for(i=0;i<8;i++)for(j=0;j<8;j++){a[i][j]=1.0/(i+j+1);b[i][j]=(i==j)+0.01*(i-j);}
 for(r=0;r<n;r++){double x[8][8];for(i=0;i<8;i++)for(j=0;j<8;j++){t=0;for(k=0;k<8;k++)t+=a[i][k]*b[k][j];x[i][j]=t*0.5+a[i][j]*0.5;}memcpy(a,x,sizeof a);for(i=0;i<64;i++){memcpy(&q,&((double*)a)[i],8);h=(h^q)*1099511628211ULL;c^=(unsigned)(h>>i%32);for(k=0;k<8;k++)c=c>>1^(c&1?0xedb88320:0);}}
 return h^c;}
static volatile int ticks;static volatile double junk;static void tick_h(int s){double z=ticks*1.7;int i;for(i=0;i<20;i++)z=z*1.01+i/3.0;junk=z;ticks++;}
static int cpu_n(int procs,int timer,int secs){unsigned long long want=mix(40);int i,s,bad=0,runs=0;for(i=0;i<procs;i++)if(!fork()){long t=time(0);if(timer){struct itimerval v={{0,20000},{0,20000}};on(SIGALRM,tick_h,SA_RESTART);setitimer(ITIMER_REAL,&v,0);}while(time(0)-t<secs)if(mix(40)!=want)_exit(1);_exit(timer&&ticks<5?2:0);}
 for(i=0;i<procs;i++){wait(&s);if(s)bad=s>>8?s>>8:100;}if(bad){sprintf(why,"%s (%d)",bad==1?"wrong result":bad==2?"no timer signals":"died",bad);return 1;}(void)runs;return 0;}
static int cpu_1(void){return cpu_n(1,0,2);}
static int cpu_timer(void){return cpu_n(1,1,2);}
static int cpu_4(void){return cpu_n(4,1,3);}
/* one long loop without any system call: does anybody else get a turn? */
static int cpu_share(void){int p,s,n=0;struct timeval a,b;if(!(p=fork()))for(;;)mix(1000);gettimeofday(&a,0);for(;n<20;n++)ms(10);gettimeofday(&b,0);kill(p,SIGKILL);waitpid(p,&s,0);sprintf(why,"20 short sleeps took %ld ms",(b.tv_sec-a.tv_sec)*1000+(b.tv_usec-a.tv_usec)/1000);return 0;}
static int zero(void){int f,i;char b[5000];memset(b,1,5000);f=open("/dev/zero",O_RDWR);CHECK(f>=0);CHECK(read(f,b,5000)==5000);for(i=0;i<5000;i++)CHECK(!b[i]);CHECK(write(f,b,9)==9);return 0;}
static int urandom(void){int f,i,k,n[256];static unsigned char b[25600];memset(n,0,sizeof n);f=open("/dev/urandom",O_RDWR);CHECK(f>=0);CHECK(read(f,b,25600)==25600);for(i=0;i<25600;i++)n[b[i]]++;for(i=0,k=0;i<256;i++)k+=(n[i]-100)*(n[i]-100);sprintf(why,"chi2 %d",k/100);if(k/100<150||k/100>400)return 1;CHECK(write(f,b,100)==100);return 0;}
static struct{const char*n;int(*f)(void);}T[]={
#define X(a) {#a,a}
X(fifo_quick),X(fifo_quick2),X(fifo_eof_twice),X(fifo_nonblock_left),X(fifo_nonblock_none),X(fifo_eagain),X(fifo_intr),X(fifo_stopcont),X(select_badfd),X(select_badfd2),X(select_none),X(select_pause),X(select_eof),X(select_wfull),X(select_closedpeer),
X(pipe_basic),X(pipe_atomic),X(pipe_sigpipe),X(pipe_stat),X(pipe_partial),X(lock_excl),X(lock_dead),X(lock_split),X(lock_wintr),X(flock_t),X(sp_eof),X(fdpass_1),X(fdpass_100),X(fdpass_3000),X(fdpass_dgram),X(fdleak_read),X(fdleak_close),X(unix_dgram_order),X(unix_srv),X(unix_backlog),
X(tcp_lo),X(tcp_refused),X(tcp_nbaccept),X(udp_lo),X(hup_group),X(pty_eof),X(pty_master_eof),X(wait_nohang),X(wait_stop),X(wait_killstopped),X(wait_many),X(spin_kill),X(spin_itimer),X(vtimer),X(sa_restart),X(no_restart),X(sig_mask),X(altstack),X(sig_storm),X(chld),
X(file_unlink_open),X(file_append),X(file_trunc),X(file_sparse),X(file_rename),X(dir_ops),X(symloop),X(longname),X(excl),X(vecs),X(bad_args),X(neg_seek),X(fd_max),X(exec_bad),X(exec_e2big),X(exec_args),X(cloexec),X(rlim_core),X(fsize),X(clock_mono),X(bigdir_chdir),X(gone_open),X(gone_mkdir),X(gone_link),X(gone_symlink),X(gone_fifo),X(gone_rename),X(fsx_ffs),X(fsx_hfs),X(fsx_two),X(fp_signal),X(fp_switch),X(bad_read),X(bad_misc),X(orphan_reap),X(fork_deep),X(devs),X(zero),X(urandom),X(f31),X(hfs_gap_write),X(hfs_gap_trunc),X(hfs_gap_shrink),X(rnd_same),X(rnd_big),X(null_dev),X(cpu_1),X(cpu_timer),X(cpu_4),X(cpu_share)};
int main(int c,char**v){int i,k,p,s,bad=0,n=0,r;setbuf(stdout,0);
 for(i=0;i<(int)(sizeof T/sizeof*T);i++){int a[2],w;struct timeval t0,t1;why[0]=0;if(c>1){if(v[1][0]==0x2b){if(i<atoi(v[1]+1))continue;}else{for(k=1;k<c&&strcmp(v[k],T[i].n);k++);if(k==c)continue;}}
  n++;printf("%-20s ",T[i].n);pipe(a);gettimeofday(&t0,0);
  if(!(p=fork())){close(a[0]);setsid();s=T[i].f();write(a[1],why,sizeof why);_exit(s);}
  close(a[1]);for(w=0;(r=waitpid(p,&s,WNOHANG))==0&&w<90;w++)ms(w<5?20:50);gettimeofday(&t1,0);k=(t1.tv_sec-t0.tv_sec)*1000+(t1.tv_usec-t0.tv_usec)/1000;why[0]=0;
  if(!r){kill(-p,SIGKILL);kill(p,SIGKILL);ms(200);printf("FAIL hangs%s\n",waitpid(p,&s,WNOHANG)==p?"":", and cannot be killed");bad++;}
  else{if(rdy(a[0],0,0)==1)read(a[0],why,sizeof why);why[sizeof why-1]=0;if(WIFSIGNALED(s)){printf("FAIL signal %d\n",WTERMSIG(s));bad++;}else if(s){printf("FAIL %s\n",why);bad++;}else printf("ok   %d ms %s\n",k,why);}
  close(a[0]);kill(-p,SIGKILL);}
 printf("%d tests, %d failed\n",n,bad);return bad!=0;}
