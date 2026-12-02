/* Nintendo Switch transport: libnx BSD sockets standing in for the Winsock calls net.c uses (UDP :27777). */
#ifndef WINSOCK_SWITCH_H
#define WINSOCK_SWITCH_H
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
typedef int SOCKET;
typedef unsigned long u_long;
#define INVALID_SOCKET (-1)
#define FIONBIO 0
typedef struct { int v; } WSADATA;
#define MAKEWORD(a,b) ((a)|((b)<<8))
static inline int WSAStartup(int v,WSADATA*w){(void)v;(void)w;return 0;} /* socketInitializeDefault() runs in main */
static inline int sw_ioctl(SOCKET s,int c,u_long*v){(void)c;int fl=fcntl(s,F_GETFL,0);return fcntl(s,F_SETFL,*v?(fl|O_NONBLOCK):(fl&~O_NONBLOCK));}
static inline int sw_recvfrom(SOCKET s,char*b,int n,int f,struct sockaddr*from,int*l){socklen_t sl=l?(socklen_t)*l:0;int r=(int)recvfrom(s,b,(size_t)n,f,from,&sl);if(l)*l=(int)sl;return r;}
#define ioctlsocket sw_ioctl
#define closesocket close
#define recvfrom sw_recvfrom
static inline const char* web_net_room(void){ return "UDP:27777"; }
#endif
