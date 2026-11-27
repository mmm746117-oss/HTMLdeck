#include "LocalServer.h"
#if defined(__APPLE__) && !__has_include(<sys/socket.h>)
// Darwin ABI declarations used solely by the experimental cross-build.
typedef unsigned long size_t; typedef long ssize_t; typedef long off_t; typedef void *pthread_t; typedef unsigned int socklen_t;
struct sockaddr_in { unsigned char sin_len,sin_family; unsigned short sin_port; unsigned int sin_addr; char sin_zero[8]; };
struct timeval { long tv_sec; int tv_usec; };
struct pollfd { int fd; short events,revents; };
#define AF_INET 2
#define SOCK_STREAM 1
#define SOL_SOCKET 0xffff
#define SO_REUSEADDR 4
#define SO_NOSIGPIPE 0x1022
#define SO_RCVTIMEO 0x1006
#define SO_SNDTIMEO 0x1005
#define POLLIN 1
#define SHUT_RDWR 2
#define SEEK_END 2
#define SEEK_SET 0
#define PATH_MAX 1024
#define NULL ((void*)0)
typedef struct __sFILE FILE; typedef struct __dirstream DIR;
#define F_SETFL 4
#define O_NONBLOCK 4
extern int fcntl(int,int,...),closedir(DIR*);extern DIR *opendir(const char*);
extern int socket(int,int,int), bind(int,const void*,socklen_t), listen(int,int), accept(int,void*,socklen_t*), setsockopt(int,int,int,const void*,socklen_t), close(int), shutdown(int,int), poll(struct pollfd*,unsigned int,int);
extern ssize_t recv(int,void*,size_t,int),send(int,const void*,size_t,int);
extern int pthread_create(pthread_t*,const void*,void*(*)(void*),void*),pthread_join(pthread_t,void**);
extern void *calloc(size_t,size_t);extern void free(void*);extern char *realpath(const char*,char*);extern size_t strlen(const char*),fread(void*,size_t,size_t,FILE*);extern int strcmp(const char*,const char*),strncmp(const char*,const char*,size_t),strcasecmp(const char*,const char*),strncasecmp(const char*,const char*,size_t),snprintf(char*,size_t,const char*,...),sscanf(const char*,const char*,...),fclose(FILE*),fseeko(FILE*,off_t,int);extern char *strchr(const char*,int),*strrchr(const char*,int),*strstr(const char*,const char*);extern void *memcpy(void*,const void*,size_t);extern FILE *fopen(const char*,const char*);extern off_t ftello(FILE*);extern unsigned long long strtoull(const char*,char**,int);
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/time.h>
#include <poll.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <limits.h>
#include <sys/types.h>
#include <dirent.h>
#include <fcntl.h>
#endif
struct HDServer { int fd; unsigned short port; int stop; pthread_t threads[4]; int workers; char root[PATH_MAX],only[PATH_MAX]; };
static unsigned short net16(unsigned short x){return __builtin_bswap16(x);}
static unsigned int net32(unsigned int x){return __builtin_bswap32(x);}
static int writeall(int fd,const void *p,size_t n){const char *s=p;while(n){ssize_t r=send(fd,s,n,
#ifdef MSG_NOSIGNAL
MSG_NOSIGNAL
#else
0
#endif
);if(r<=0)return 0;s+=r;n-=r;}return 1;}
static void reply(int fd,int status,const char *reason){char b[256];int n=snprintf(b,sizeof b,"HTTP/1.1 %d %s\r\nContent-Length: 0\r\nConnection: close\r\nCross-Origin-Resource-Policy: same-origin\r\n\r\n",status,reason);writeall(fd,b,n);}
static int hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
static int decode(const char *s,char *d,size_t cap){size_t n=0;if(*s!='/')return 0;for(;*s&&*s!='?';s++){unsigned char c=*s;if(c=='%'){if(!s[1]||!s[2])return 0;int a=hex(s[1]),b=hex(s[2]);if(a<0||b<0)return 0;c=a*16+b;s+=2;}if(c<32||c==127||c=='\\'||n+1>=cap)return 0;d[n++]=c;}d[n]=0;for(char *p=d;*p;){while(*p=='/')p++;char *q=p;while(*q&&*q!='/')q++;if((q-p==1&&p[0]=='.')||(q-p==2&&p[0]=='.'&&p[1]=='.'))return 0;p=q;}return 1;}
static const char *mime(const char *p){const char *e=strrchr(p,'.');if(!e)return "application/octet-stream";
#define M(a,b) if(!strcasecmp(e,a))return b
M(".html","text/html; charset=utf-8");M(".htm","text/html; charset=utf-8");M(".xhtml","application/xhtml+xml");M(".css","text/css; charset=utf-8");M(".js","text/javascript; charset=utf-8");M(".mjs","text/javascript; charset=utf-8");M(".json","application/json");M(".webmanifest","application/manifest+json");M(".wasm","application/wasm");M(".svg","image/svg+xml");M(".png","image/png");M(".jpg","image/jpeg");M(".jpeg","image/jpeg");M(".gif","image/gif");M(".webp","image/webp");M(".ico","image/x-icon");M(".avif","image/avif");M(".mp3","audio/mpeg");M(".ogg","audio/ogg");M(".wav","audio/wav");M(".m4a","audio/mp4");M(".mp4","video/mp4");M(".webm","video/webm");M(".woff2","font/woff2");M(".woff","font/woff");M(".ttf","font/ttf");M(".pdf","application/pdf");M(".txt","text/plain; charset=utf-8");M(".md","text/plain; charset=utf-8");M(".csv","text/csv; charset=utf-8");M(".zip","application/zip");return "application/octet-stream";
#undef M
}
static int header(char *req,const char *name,char *out,size_t cap){size_t n=strlen(name);char *p=strstr(req,"\r\n");while(p&&p[2]&&p[2]!='\r'){p+=2;char *e=strstr(p,"\r\n");if(!e)break;if((size_t)(e-p)>n&&!strncasecmp(p,name,n)&&p[n]==':'){p+=n+1;while(p<e&&(*p==' '||*p=='\t'))p++;if((size_t)(e-p)>=cap)return 0;memcpy(out,p,e-p);out[e-p]=0;return 1;}p=e;}return 0;}
static void serve(HDServer *s,int fd){char req[16384],method[16],target[4096],version[16],path[PATH_MAX],candidate[PATH_MAX],real[PATH_MAX],host[128],expected[128],site[128],origin[128],range[128];size_t n=0;while(n<sizeof req-1){ssize_t r=recv(fd,req+n,sizeof req-1-n,0);if(r<=0||__atomic_load_n(&s->stop,__ATOMIC_ACQUIRE))return;n+=r;req[n]=0;if(strstr(req,"\r\n\r\n"))break;}if(!strstr(req,"\r\n\r\n")||sscanf(req,"%15s %4095s %15s",method,target,version)!=3){reply(fd,400,"Bad Request");return;}
 int head=!strcmp(method,"HEAD");if(!head&&strcmp(method,"GET")){reply(fd,405,"Method Not Allowed");return;}snprintf(expected,sizeof expected,"127.0.0.1:%u",s->port);if(!header(req,"Host",host,sizeof host)||strcmp(host,expected)){reply(fd,403,"Forbidden");return;}if(header(req,"Sec-Fetch-Site",site,sizeof site)&&(!strcmp(site,"cross-site")||!strcmp(site,"same-site"))){reply(fd,403,"Forbidden");return;}if(header(req,"Origin",origin,sizeof origin)){char allowed[160];snprintf(allowed,sizeof allowed,"http://%s",expected);if(strcmp(origin,allowed)){reply(fd,403,"Forbidden");return;}}
 if(!decode(target,path,sizeof path)){reply(fd,400,"Bad Request");return;}if(path[strlen(path)-1]=='/'){size_t l=strlen(path);if(l+11>=sizeof path){reply(fd,400,"Bad Request");return;}memcpy(path+l,"index.html",11);}if(s->only[0]&&strcmp(path+1,s->only)){reply(fd,404,"Not Found");return;}int k=snprintf(candidate,sizeof candidate,"%s%s",s->root,path);if(k<0||(size_t)k>=sizeof candidate||!realpath(candidate,real)){reply(fd,404,"Not Found");return;}size_t rootlen=strlen(s->root);if(strncmp(real,s->root,rootlen)||real[rootlen]!='/'){reply(fd,403,"Forbidden");return;}if(s->only[0]&&strcmp(real+rootlen+1,s->only)){reply(fd,403,"Forbidden");return;}DIR *dir=opendir(real);if(dir){closedir(dir);reply(fd,404,"Not Found");return;}FILE *f=fopen(real,"rb");if(!f||fseeko(f,0,SEEK_END)){if(f)fclose(f);reply(fd,404,"Not Found");return;}off_t sz=ftello(f);if(sz<0){fclose(f);reply(fd,404,"Not Found");return;}unsigned long long start=0,end=sz?(unsigned long long)sz-1:0;int partial=0;if(header(req,"Range",range,sizeof range)&&!strncmp(range,"bytes=",6)&&sz>0){char *p=range+6,*q=NULL;unsigned long long a=strtoull(p,&q,10);if(q&&q!=p&&*q=='-'){start=a;if(q[1]){char *tail=NULL;end=strtoull(q+1,&tail,10);if(!tail||*tail)end=0;}partial=1;}else if(*p=='-'){char *tail=NULL;unsigned long long count=strtoull(p+1,&tail,10);if(tail&&!*tail&&count){start=count>=(unsigned long long)sz?0:sz-count;partial=1;}}if(end>=(unsigned long long)sz)end=sz-1;if(start>end||start>=(unsigned long long)sz){char b[256];int l=snprintf(b,sizeof b,"HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */%llu\r\nContent-Length: 0\r\nConnection: close\r\n\r\n",(unsigned long long)sz);writeall(fd,b,l);fclose(f);return;}}
 unsigned long long left=sz?end-start+1:0;char b[1024],extra[160]="";if(partial)snprintf(extra,sizeof extra,"Content-Range: bytes %llu-%llu/%llu\r\n",start,end,(unsigned long long)sz);int l=snprintf(b,sizeof b,"HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %llu\r\n%sAccept-Ranges: bytes\r\nCache-Control: no-store\r\nCross-Origin-Resource-Policy: same-origin\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n",partial?"206 Partial Content":"200 OK",mime(real),left,extra);if(writeall(fd,b,l)&&!head&&!fseeko(f,start,SEEK_SET)){char buf[32768];while(left&&!__atomic_load_n(&s->stop,__ATOMIC_ACQUIRE)){size_t want=left>sizeof buf?sizeof buf:left;size_t got=fread(buf,1,want,f);if(!got||!writeall(fd,buf,got))break;left-=got;}}fclose(f);}
static void *run(void *arg){HDServer *s=arg;while(!__atomic_load_n(&s->stop,__ATOMIC_ACQUIRE)){struct pollfd p={s->fd,POLLIN,0};if(poll(&p,1,200)<=0)continue;if(!(p.revents&POLLIN))continue;int c=accept(s->fd,NULL,NULL);if(c<0)continue;fcntl(c,F_SETFL,0);struct timeval t={2,0};setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t);setsockopt(c,SOL_SOCKET,SO_SNDTIMEO,&t,sizeof t);
#ifdef SO_NOSIGPIPE
int one=1;setsockopt(c,SOL_SOCKET,SO_NOSIGPIPE,&one,sizeof one);
#endif
serve(s,c);close(c);}return NULL;}
HDServer *HDStart(const char *root,const char *only,unsigned short port){HDServer *s=calloc(1,sizeof *s);if(!s)return NULL;if(!realpath(root,s->root)|| (only&&strlen(only)>=sizeof s->only)){free(s);return NULL;}if(only)memcpy(s->only,only,strlen(only)+1);s->port=port;s->fd=socket(AF_INET,SOCK_STREAM,0);if(s->fd<0){free(s);return NULL;}int one=1;setsockopt(s->fd,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);struct sockaddr_in a={0};
#ifdef __APPLE__
a.sin_len=sizeof a;
#endif
a.sin_family=AF_INET;a.sin_port=net16(port);
#if defined(__APPLE__) && !__has_include(<sys/socket.h>)
a.sin_addr=net32(0x7f000001);
#else
a.sin_addr.s_addr=net32(0x7f000001);
#endif
if(bind(s->fd,(void*)&a,sizeof a)||listen(s->fd,16)||fcntl(s->fd,F_SETFL,O_NONBLOCK)){close(s->fd);free(s);return NULL;}for(int i=0;i<4;i++){if(pthread_create(&s->threads[i],NULL,run,s))break;s->workers++;}if(!s->workers){close(s->fd);free(s);return NULL;}return s;}
void HDStop(HDServer *s){if(!s)return;__atomic_store_n(&s->stop,1,__ATOMIC_RELEASE);shutdown(s->fd,SHUT_RDWR);for(int i=0;i<s->workers;i++)pthread_join(s->threads[i],NULL);close(s->fd);free(s);}
