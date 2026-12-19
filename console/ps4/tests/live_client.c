#include "../src/arcadia.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char**argv){
 ArcClient c;if(argc!=2)return 2;arc_init(&c,"127.0.0.1",(unsigned)atoi(argv[1]));
 if(arc_local_host("8.8.8.8")||!arc_local_host("192.168.1.100"))return 3;
 if(arc_pair_start(&c)<0){fprintf(stderr,"%s\n",c.error);return 4;}
 if(arc_pair_poll(&c)!=0)return 5;
 printf("%s\n",c.code);fflush(stdout);if(getchar()==EOF)return 6;
 if(arc_pair_poll(&c)!=1){fprintf(stderr,"poll: %s\n",c.error);return 7;}
 if(arc_refresh(&c)<0||strcmp(c.name,"ConsoleHost")){fprintf(stderr,"refresh: %s\n",c.error);return 8;}
 if(arc_create(&c)<0||arc_refresh(&c)<0||c.count!=1||strcmp(c.rooms[0].name,"PS4 lobby")||!c.rooms[0].is_owner)return 9;
 if(arc_leave(&c)<0||arc_refresh(&c)<0||c.count)return 10;
 if(arc_match(&c)<0||arc_leave(&c)<0||arc_logout(&c)<0||c.token[0])return 11;
 puts("PASS: portable C device pairing, identity, lobby, matchmaking and logout");
 return 0;
}
