/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <JavaScriptCore/JavaScript.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv) {
    if(argc!=2 || (strcmp(argv[1],"js") && strcmp(argv[1],"wasm")))return 2;
    int wasm=!strcmp(argv[1],"wasm");
    const char *source=wasm?
        "typeof WebAssembly==='object' && new WebAssembly.Instance(new WebAssembly.Module(new Uint8Array([0,97,115,109,1,0,0,0]))) instanceof WebAssembly.Instance":
        "(()=>{let s=0;for(let i=0;i<100000;i++)s+=i;return s===4999950000 && JSON.parse(JSON.stringify({a:[1,2]})).a[1]===2;})()";
    JSGlobalContextRef ctx=JSGlobalContextCreate(NULL);
    JSStringRef script=JSStringCreateWithUTF8CString(source);
    JSValueRef exception=NULL;
    JSValueRef value=JSEvaluateScript(ctx,script,NULL,NULL,1,&exception);
    int ok=value && !exception && JSValueToBoolean(ctx,value);
    if(exception){
        JSStringRef message=JSValueToStringCopy(ctx,exception,NULL);
        if(message){char buf[512];JSStringGetUTF8CString(message,buf,sizeof(buf));fprintf(stderr,"%s\n",buf);JSStringRelease(message);}
    }
    JSStringRelease(script);JSGlobalContextRelease(ctx);
    printf("%s: %s\n",wasm?"WebAssembly":"JavaScript",ok?"PASS":"FAIL");
    return ok?0:1;
}
