/* Independent ARCADIA API client. No Sony network/proprietary-game protocols. */
#include "arcadia.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/time.h>
#ifdef ARCADIA_PS4
#include <orbis/Net.h>
#include <orbis/Sysmodule.h>
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#endif
#define BUF 65536
static int err(ArcClient*c,const char*msg){snprintf(c->error,sizeof c->error,"%s",msg);return -1;}
int arc_local_host(const char *host){
 unsigned a,b,c,d;char extra;
 if(!host||strlen(host)>15||strspn(host,"0123456789.")!=strlen(host))return 0;
 if(sscanf(host,"%u.%u.%u.%u%c",&a,&b,&c,&d,&extra)!=4||a>255||b>255||c>255||d>255)return 0;
 /* Reject anything except loopback and RFC1918 addresses. */
 return a==127||a==10||(a==172&&b>=16&&b<=31)||(a==192&&b==168);
}
int arc_net_init(void){
#ifdef ARCADIA_PS4
 sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
 return sceNetInit();
#else
 return 0;
#endif
}
void arc_init(ArcClient*c,const char*host,unsigned port){memset(c,0,sizeof *c);snprintf(c->host,sizeof c->host,"%s",host);c->port=port;}
#ifdef ARCADIA_PS4
static int sock_open(const char*host,unsigned port){
 OrbisNetSockaddr sa;int fd;unsigned a,b,c,d;struct timeval tv={4,0};
 memset(&sa,0,sizeof sa);sa.len=sizeof sa;sa.sa_family=ORBIS_NET_AF_INET;
 if(sscanf(host,"%u.%u.%u.%u",&a,&b,&c,&d)!=4)return -1;
 sa.sa_data[0]=(char)(port>>8);sa.sa_data[1]=(char)port;sa.sa_data[2]=(char)a;sa.sa_data[3]=(char)b;sa.sa_data[4]=(char)c;sa.sa_data[5]=(char)d;
 fd=sceNetSocket("arcadia",ORBIS_NET_AF_INET,ORBIS_NET_SOCK_STREAM,0);
 if(fd<0)return -1;
 /* BSD-compatible socket timeouts; failure is tolerated because UI runs networking on a worker. */
 sceNetSetsockopt(fd,0xffff,0x1005,&tv,sizeof tv);
 sceNetSetsockopt(fd,0xffff,0x1006,&tv,sizeof tv);
 if(sceNetConnect(fd,&sa,sizeof sa)<0){sceNetSocketClose(fd);return -1;}return fd;
}
static int send_data(int fd,const char*p,size_t n){return sceNetSend(fd,p,n,0);}
static int recv_data(int fd,char*p,size_t n){return sceNetRecv(fd,p,n,0);}
static void sock_close(int fd){sceNetSocketClose(fd);}
#else
static int sock_open(const char*host,unsigned port){
 struct sockaddr_in sa;int fd;struct timeval tv={4,0};
 memset(&sa,0,sizeof sa);sa.sin_family=AF_INET;sa.sin_port=htons((uint16_t)port);
 if(inet_pton(AF_INET,host,&sa.sin_addr)!=1)return -1;
 fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return -1;
 setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);
 if(connect(fd,(struct sockaddr*)&sa,sizeof sa)<0){close(fd);return -1;}return fd;
}
static int send_data(int fd,const char*p,size_t n){return (int)send(fd,p,n,MSG_NOSIGNAL);}
static int recv_data(int fd,char*p,size_t n){return (int)recv(fd,p,n,0);}
static void sock_close(int fd){close(fd);}
#endif
static const char *ws(const char*p){while(*p&&isspace((unsigned char)*p))p++;return p;}
static const char *str_end(const char*p){if(*p!='"')return NULL;for(p++;*p;p++){if(*p=='"')return p+1;if(*p=='\\'){p++;if(!*p)return NULL;}}return NULL;}
static const char *skip_value(const char*p,int depth){
 if(depth>16)return NULL;
 p=ws(p);if(*p=='"')return str_end(p);
 if(*p=='{'||*p=='['){char close=*p=='{'?'}':']';int object=*p=='{';p=ws(p+1);if(*p==close)return p+1;
 for(;;){if(object){p=str_end(p);if(!p)return NULL;p=ws(p);if(*p!=':')return NULL;p++;}
 p=skip_value(p,depth+1);if(!p)return NULL;p=ws(p);if(*p==close)return p+1;if(*p!=',')return NULL;p=ws(p+1);}}
 if(!*p)return NULL;
 const char*q=p;while(*q&&*q!=','&&*q!=']'&&*q!='}'&&!isspace((unsigned char)*q))q++;
 return q>p?q:NULL;
}
static const char *field(const char*p,const char*key){
 p=ws(p);if(*p++!='{')return NULL;p=ws(p);
 while(*p=='"'){const char*b=p+1,*e=str_end(p);if(!e)return NULL;
 p=ws(e);if(*p++!=':')return NULL;p=ws(p);
 if((size_t)(e-b-1)==strlen(key)&&memcmp(b,key,strlen(key))==0)return p;
 p=skip_value(p,0);if(!p)return NULL;p=ws(p);if(*p++!=',')return NULL;p=ws(p);}
 return NULL;
}
static int get_string(const char*obj,const char*key,char*out,size_t n){
 const char*p=field(obj,key),*e;size_t i=0;if(!p||!(e=str_end(p))||n==0)return 0;
 for(p++;p<e-1&&i+1<n;p++){unsigned char ch=(unsigned char)*p;if(ch=='\\'){p++;if(p>=e-1)break;ch=(unsigned char)*p;if(ch=='u'){if(e-p<6)return 0;p+=4;ch='?';}else if(ch!='\\'&&ch!='"'&&ch!='/')ch=' ';}
 out[i++]=(ch>=32&&ch<=126)?(char)ch:'?';}out[i]=0;return p==e-1;
}
static int get_int(const char*obj,const char*key,int*out){const char*p=field(obj,key);char*e;long v;if(!p)return 0;v=strtol(p,&e,10);if(e==p||v<0||v>2147483647)return 0;*out=(int)v;return 1;}
static int id_valid(const char*s){return strlen(s)==12&&strspn(s,"0123456789abcdef")==12;}
static int request(ArcClient*c,const char*method,const char*route,const char*payload,char*out){
 char header[1024],auth[128]="";int fd,len,n,status;size_t used=0;const char*b=payload?payload:"";
 if(!arc_local_host(c->host)||c->port<1||c->port>65535)return err(c,"Use a private local IPv4 address");
 if(c->token[0])snprintf(auth,sizeof auth,"Authorization: Bearer %s\r\n",c->token);
 len=snprintf(header,sizeof header,"%s /v1%s HTTP/1.0\r\nHost: %s:%u\r\nConnection: close\r\n%sContent-Type: application/json\r\nContent-Length: %zu\r\n\r\n",method,route,c->host,c->port,auth,strlen(b));
 if(len<0||(size_t)len>=sizeof header)return err(c,"Request too large");
 fd=sock_open(c->host,c->port);if(fd<0)return err(c,"Cannot reach ARCADIA server");
 for(int part=0;part<2;part++){const char*p=part?b:header;size_t left=part?strlen(b):(size_t)len;
 while(left){n=send_data(fd,p,left);if(n<=0){sock_close(fd);return err(c,"Network send failed");}p+=n;left-=n;}}
 while(used<BUF-1){n=recv_data(fd,out+used,BUF-1-used);if(n<0){sock_close(fd);return err(c,"Network read failed");}if(!n)break;used+=(size_t)n;}
 sock_close(fd);out[used]=0;if(used==BUF-1)return err(c,"Server response too large");
 char*body=strstr(out,"\r\n\r\n");if(!body||sscanf(out,"HTTP/%*s %d",&status)!=1)return err(c,"Invalid HTTP reply");
 body+=4;memmove(out,body,strlen(body)+1);
 if(status!=200){char msg[100];if(get_string(out,"error",msg,sizeof msg))return err(c,msg);return err(c,"Server request rejected");}
 c->error[0]=0;return 0;
}
static int send_simple(ArcClient*c,const char*method,const char*route,const char*payload,char*out){return request(c,method,route,payload,out);}
int arc_pair_start(ArcClient*c){char*out=malloc(BUF);int r=-1;if(!out)return err(c,"Out of memory");c->secret[0]=c->code[0]=0;
 if(!send_simple(c,"POST","/device/start","{\"platform\":\"ps4\"}",out)){
 if(get_string(out,"code",c->code,sizeof c->code)&&strlen(c->code)==6&&strspn(c->code,"0123456789")==6&&get_string(out,"device_secret",c->secret,sizeof c->secret)&&strlen(c->secret)>=32)r=0;else err(c,"Invalid pairing response");}free(out);return r;}
int arc_pair_poll(ArcClient*c){char*out=malloc(BUF),b[100],state[16];int r=-1;
 if(!out)return err(c,"Out of memory");
 if(!c->secret[0]||strspn(c->secret,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=strlen(c->secret)){free(out);return err(c,"Start pairing first");}
 snprintf(b,sizeof b,"{\"device_secret\":\"%s\"}",c->secret);
 if(!send_simple(c,"POST","/device/poll",b,out)&&get_string(out,"state",state,sizeof state)){
 if(!strcmp(state,"pending"))r=0;
 else if(!strcmp(state,"approved")&&get_string(out,"token",c->token,sizeof c->token)&&strspn(c->token,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==strlen(c->token)&&strlen(c->token)>=32&&get_string(out,"name",c->name,sizeof c->name)){c->secret[0]=c->code[0]=0;r=1;}
 else err(c,"Invalid device token");}
 free(out);return r;}
int arc_refresh(ArcClient*c){char*out=malloc(BUF);int r=-1;if(!out)return err(c,"Out of memory");
 if(!c->token[0]){err(c,"Pair your console first");goto end;}
 if(send_simple(c,"POST","/presence","{\"platform\":\"ps4\"}",out)||send_simple(c,"GET","/me",NULL,out))goto end;
 if(!get_int(out,"id",&c->user_id)||!get_string(out,"name",c->name,sizeof c->name)){err(c,"Invalid profile");goto end;}
 if(send_simple(c,"GET","/rooms",NULL,out))goto end;
 const char*p=field(out,"rooms");if(!p||*p!='['){err(c,"Invalid rooms response");goto end;}
 c->count=0;p=ws(p+1);
 while(*p=='{'&&c->count<ARC_MAX_ROOMS){ArcRoom room={0};int owner=0;
 if(!get_string(p,"id",room.id,sizeof room.id)||!id_valid(room.id)||!get_string(p,"name",room.name,sizeof room.name)||!get_int(p,"players",&room.players)||!get_int(p,"capacity",&room.capacity)||!get_int(p,"owner",&owner)){err(c,"Invalid room");goto end;}
 room.is_owner=owner==c->user_id;c->rooms[c->count++]=room;
 p=skip_value(p,0);if(!p){err(c,"Invalid list");goto end;}p=ws(p);if(*p!=',')break;p=ws(p+1);}
 if(send_simple(c,"GET","/friends",NULL,out))goto end;
 c->friends=0;p=field(out,"friends");if(p&&*p=='['){p=ws(p+1);while(*p=='{'&&c->friends<1000){int accepted=0;if(get_int(p,"accepted",&accepted)&&accepted)c->friends++;p=skip_value(p,0);if(!p)break;p=ws(p);if(*p!=',')break;p=ws(p+1);}}
 r=0;
 end:free(out);return r;
}
static int room_action(ArcClient*c,const char*route,const char*body){char*out=malloc(BUF),id[13];int r=-1;if(!out)return err(c,"Out of memory");
 if(!send_simple(c,"POST",route,body,out)){if(get_string(out,"id",id,sizeof id)&&id_valid(id)){strcpy(c->active_room,id);r=0;}else err(c,"Invalid room response");}free(out);return r;}
int arc_create(ArcClient*c){return room_action(c,"/rooms","{\"game\":\"arcadia-demo\",\"name\":\"PS4 lobby\",\"capacity\":8}");}
int arc_match(ArcClient*c){return room_action(c,"/matchmaking","{\"game\":\"arcadia-demo\"}");}
int arc_join(ArcClient*c,const char*id){char path[64];if(!id_valid(id))return err(c,"Invalid room ID");snprintf(path,sizeof path,"/rooms/%s/join",id);return room_action(c,path,"{}");}
int arc_leave(ArcClient*c){char*out=malloc(BUF),path[64];int r;if(!out)return err(c,"Out of memory");if(!id_valid(c->active_room)){free(out);return err(c,"No active room");}
 snprintf(path,sizeof path,"/rooms/%s/leave",c->active_room);r=send_simple(c,"POST",path,"{}",out);if(!r)c->active_room[0]=0;free(out);return r;}
int arc_logout(ArcClient*c){char*out=malloc(BUF);int r=-1;if(out){r=send_simple(c,"POST","/auth/logout","{}",out);free(out);}c->token[0]=c->name[0]=c->active_room[0]=0;c->count=0;c->friends=0;return r;}

/* Low-rate demo snapshot transport; no commercial game protocol. */
int arc_state_send(ArcClient*c,int seq,int x,int y){
 char route[64],body[100],*out;int r;
 if(!id_valid(c->active_room)||seq<1||x<0||x>10000||y<0||y>10000)return err(c,"Invalid room or state");
 out=malloc(BUF);if(!out)return err(c,"Out of memory");
 snprintf(route,sizeof route,"/rooms/%s/state",c->active_room);
 snprintf(body,sizeof body,"{\"seq\":%d,\"x\":%d,\"y\":%d}",seq,x,y);
 r=send_simple(c,"POST",route,body,out);free(out);return r;
}
int arc_state_read(ArcClient*c,ArcPeerState*out,size_t capacity){
 char route[64],*response;int count=0,result=-1;ArcPeerState temporary[ARC_MAX_PEERS];
 if(!out||capacity<1||capacity>ARC_MAX_PEERS||!id_valid(c->active_room))return err(c,"Invalid room or output capacity");
 response=malloc(BUF);if(!response)return err(c,"Out of memory");
 snprintf(route,sizeof route,"/rooms/%s/state",c->active_room);
 if(send_simple(c,"GET",route,NULL,response))goto done;
 const char*p=field(response,"players");
 if(!p||*p!='['){err(c,"Invalid state list");goto done;}
 p=ws(p+1);
 while(*p=='{'){
  ArcPeerState state;
  if(count>=ARC_MAX_PEERS||!get_int(p,"id",&state.id)||state.id<1||
     !get_int(p,"seq",&state.seq)||state.seq<1||
     !get_int(p,"x",&state.x)||state.x>10000||!get_int(p,"y",&state.y)||state.y>10000){
      err(c,"Invalid player state");goto done;
  }
  temporary[count++]=state;p=skip_value(p,0);if(!p){err(c,"Invalid player object");goto done;}
  p=ws(p);if(*p==']')break;if(*p!=','){err(c,"Invalid state list");goto done;}p=ws(p+1);
 }
 if(*p!=']'||(size_t)count>capacity){err(c,"State list exceeds output capacity or is malformed");goto done;}
 memcpy(out,temporary,(size_t)count*sizeof *out);result=count;
 done:free(response);return result;
}
