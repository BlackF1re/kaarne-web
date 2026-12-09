/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <webp/decode.h>
#include <webp/demux.h>
#include <webp/encode.h>

static int check(int w,int h,int lossless) {
    size_t pixels=(size_t)w*h, bytes=pixels*4;
    uint8_t *rgb=malloc(pixels*3), *direct=malloc(bytes+32);
    uint8_t *encoded=NULL,*rgba=NULL;
    WebPDemuxer *demux=NULL;
    WebPIterator frame={0};
    int have_frame=0,ok=0;
    if(!rgb||!direct)goto done;
    for(size_t i=0;i<pixels;i++){
        rgb[3*i]=(uint8_t)(i*17);rgb[3*i+1]=(uint8_t)(i/7);rgb[3*i+2]=(uint8_t)(i*53);
    }
    size_t len=lossless?WebPEncodeLosslessRGB(rgb,w,h,w*3,&encoded):WebPEncodeRGB(rgb,w,h,w*3,90,&encoded);
    if(!len)goto done;
    WebPData data={encoded,len};
    demux=WebPDemux(&data);
    if(!demux||!(have_frame=WebPDemuxGetFrame(demux,1,&frame)))goto done;
    if(frame.has_alpha||!frame.complete||frame.width!=w||frame.height!=h)goto done;
    int rw=0,rh=0;
    rgba=WebPDecodeRGBA(frame.fragment.bytes,frame.fragment.size,&rw,&rh);
    if(!rgba||rw!=w||rh!=h)goto done;
    memset(direct,0xA5,bytes+32);
    if(WebPDecodeBGRAInto(frame.fragment.bytes,frame.fragment.size,direct+16,bytes,w*4)!=direct+16)goto done;
    for(size_t i=0;i<pixels;i++){
        const uint8_t *p=rgba+4*i,*q=direct+16+4*i;
        if(q[0]!=p[2]||q[1]!=p[1]||q[2]!=p[0]||q[3]!=p[3]||q[3]!=255)goto done;
    }
    for(size_t i=0;i<16;i++)if(direct[i]!=0xA5||direct[16+bytes+i]!=0xA5)goto done;
    ok=1;
done:
    WebPFree(rgba);
    if(have_frame)WebPDemuxReleaseIterator(&frame);
    if(demux)WebPDemuxDelete(demux);
    WebPFree(encoded);free(direct);free(rgb);
    printf("%dx%d %s: %s\n",w,h,lossless?"lossless":"lossy",ok?"PASS":"FAIL");
    return ok;
}
int main(void){
    int ok=1;
    for(int mode=0;mode<2;mode++){
        ok&=check(1,1,mode);ok&=check(37,19,mode);ok&=check(3072,2048,mode);
    }
    return ok?0:1;
}
