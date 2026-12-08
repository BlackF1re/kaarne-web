/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <JavaScriptCore/JavaScript.h>
#include <stdio.h>
int main(void) {
    JSGlobalContextRef ctx=JSGlobalContextCreate(NULL);
    JSStringRef script=JSStringCreateWithUTF8CString(
        "(()=>{let s=0;for(let i=0;i<100000;i++)s+=i;"
        "return s===4999950000 && new WebAssembly.Instance(new WebAssembly.Module("
        "new Uint8Array([0,97,115,109,1,0,0,0]))) instanceof WebAssembly.Instance;})()");
    JSValueRef exception=NULL;
    JSValueRef value=JSEvaluateScript(ctx,script,NULL,NULL,1,&exception);
    int ok=value && !exception && JSValueToBoolean(ctx,value);
    JSStringRelease(script);JSGlobalContextRelease(ctx);
    puts(ok?"JavaScript and WebAssembly: PASS":"JavaScript or WebAssembly: FAIL");
    return ok?0:1;
}
