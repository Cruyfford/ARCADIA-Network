/* Optional reported-version lookup, restricted to already loaded libkernel
   modules. No fingerprint is taken as proof of jailbreaking or compatibility. */
#include "../../ps4-plugin/src/compat.h"
#include <orbis/libkernel.h>
#include <string.h>
#include <stddef.h>
typedef int32_t (*GetVersion)(OrbisKernelSwVersion *);
_Static_assert(sizeof(OrbisKernelSwVersion)==40,"Unexpected version ABI");

ArcadiaCompatibility arcadia_link_firmware(void){
 /* SDKs disagree about whether the list size is bytes or elements.
    A 256-byte request with 256 handles is safe for both conventions.
    Only the first 64 entries are needed; typical libkernel is loaded early. */
 OrbisKernelModule handles[256]={0};
 size_t count=0;
 if(sceKernelGetModuleList(handles,256,&count)<0)
  return arcadia_classify_firmware(0,0);
 if(count>64)count=64;
 for(size_t i=0;i<count;i++){
  OrbisKernelModuleInfo info={0};info.size=sizeof info;
  if(sceKernelGetModuleInfo(handles[i],&info)<0)continue;
  info.name[sizeof info.name-1]=0;
  const char *name=strrchr(info.name,'/');name=name?name+1:info.name;
  if(strcmp(name,"libkernel.sprx")&&strcmp(name,"libkernel_web.sprx")&&strcmp(name,"libkernel_sys.sprx"))continue;
  void *p=NULL;
  if(sceKernelDlsym((int32_t)handles[i],"sceKernelGetSystemSwVersion",&p)<0||!p)continue;
  GetVersion query=NULL;
  if(sizeof query!=sizeof p)continue;
  memcpy(&query,&p,sizeof query);
  OrbisKernelSwVersion version={0};version.Size=sizeof version;
  int32_t rc=query(&version);
  return arcadia_classify_firmware(version.Version,rc==0);
 }
 return arcadia_classify_firmware(0,0);
}
