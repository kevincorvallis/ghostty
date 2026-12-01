#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int allocations;
static void *test_malloc(size_t size) {
    allocations++;
    if (!size || size > 8 * 1024 * 1024) return NULL;
    return malloc(size);
}
#define STBI_MALLOC(n) test_malloc(n)
#define STBI_REALLOC(p,n) realloc(p,n)
#define STBI_FREE(p) free(p)
#define STBI_ONLY_PNG
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STBIR_MALLOC(n,c) test_malloc(n)
#define STBIR_FREE(p,c) free(p)
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize.h"

#ifndef GHOSTTY_BASELINE_TEST
static void rejected_sizes(void) {
    unsigned char input[4] = {0}, output[4] = {77,77,77,77};
    const int cases[][7] = {
        {-1,1,0,1,1,0,4}, {0,1,0,1,1,0,4}, {1,-1,0,1,1,0,4},
        {1,1,0,-1,1,0,4}, {1,1,0,1,0,0,4}, {1,1,0,1,1,0,-1},
        {1,1,0,1,1,0,65}, {INT_MAX,1,0,1,1,0,4}, {1,INT_MAX,0,1,1,0,4},
        {1,1,0,INT_MAX,1,0,4}, {1,1,0,1,INT_MAX,0,4},
        {1,1,INT_MIN,1,1,0,4}, {1,1,0,1,1,INT_MIN,4},
        {2,2,1,1,1,0,4}, {1,1,0,2,2,1,4},
        {1,1,0,67108864,2,0,4}, {536870912,1,0,1,1,0,1}
    };
    size_t i;
    for (i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        const int *c=cases[i]; allocations=0;
        assert(!stbir_resize_uint8(input,c[0],c[1],c[2],output,c[3],c[4],c[5],c[6]));
        assert(allocations==0);
        assert(output[0]==77 && output[3]==77);
    }
    {
        const float bad[] = { NAN, INFINITY, -INFINITY, FLT_MAX, -FLT_MAX };
        size_t n;
        for (n=0;n<sizeof(bad)/sizeof(bad[0]);n++) {
            allocations=0;
            assert(!stbir_resize_subpixel(input,1,1,0,output,1,1,0,STBIR_TYPE_UINT8,4,-1,0,
                STBIR_EDGE_CLAMP,STBIR_EDGE_CLAMP,STBIR_FILTER_DEFAULT,STBIR_FILTER_DEFAULT,STBIR_COLORSPACE_LINEAR,NULL,
                1,1,bad[n],0));
            assert(allocations==0 && output[0]==77);
            assert(!stbir_resize_region(input,1,1,0,output,1,1,0,STBIR_TYPE_UINT8,4,-1,0,
                STBIR_EDGE_CLAMP,STBIR_EDGE_CLAMP,STBIR_FILTER_DEFAULT,STBIR_FILTER_DEFAULT,STBIR_COLORSPACE_LINEAR,NULL,
                bad[n],0,1,1));
            assert(allocations==0 && output[0]==77);
        }
        assert(!stbir_resize_region(input,1,1,0,output,1,1,0,STBIR_TYPE_UINT8,4,-1,0,
            STBIR_EDGE_CLAMP,STBIR_EDGE_CLAMP,STBIR_FILTER_DEFAULT,STBIR_FILTER_DEFAULT,STBIR_COLORSPACE_LINEAR,NULL,
            1,0,0,1));
        assert(!stbir_resize_region(input,1,1,0,output,1,1,0,STBIR_TYPE_UINT8,4,-1,0,
            STBIR_EDGE_CLAMP,STBIR_EDGE_CLAMP,STBIR_FILTER_DEFAULT,STBIR_FILTER_DEFAULT,STBIR_COLORSPACE_LINEAR,NULL,
            0,0,0,1));
        assert(!stbir_resize_subpixel(input,1,1,0,output,1,1,0,STBIR_TYPE_UINT8,4,-1,0,
            STBIR_EDGE_CLAMP,STBIR_EDGE_CLAMP,STBIR_FILTER_DEFAULT,STBIR_FILTER_DEFAULT,STBIR_COLORSPACE_LINEAR,NULL,
            0,1,0,0));
        assert(allocations==0);
    }
    /* Overflow at an old unsigned 32-bit PNG conversion product must not allocate. */
    allocations=0;
    assert(stbi__convert_format16(NULL,1,4,65536,65536)==NULL);
    assert(allocations==0);
    {
        stbi__uint16 *gray=malloc(2*sizeof(*gray)), *rgba;
        gray[0]=1234;gray[1]=65535;
        rgba=stbi__convert_format16(gray,1,4,2,1);
        assert(rgba && rgba[0]==1234 && rgba[1]==1234 && rgba[2]==1234 && rgba[3]==65535);
        assert(rgba[4]==65535 && rgba[7]==65535);free(rgba);
    }
    {
        stbir__info info;int value;
        assert(stbir__checked_mul(INT_MAX,1,&value) && value==INT_MAX);
        assert(!stbir__checked_mul(INT_MAX,2,&value));
        assert(stbir__checked_add(INT_MAX-1,1,&value) && value==INT_MAX);
        assert(!stbir__checked_add(INT_MAX,1,&value));
        stbir__setup(&info,32768,32768,32768,1,4);
        stbir__calculate_transform(&info,0,0,1,1,NULL);
        stbir__choose_filter(&info,STBIR_FILTER_DEFAULT,STBIR_FILTER_DEFAULT);
        assert(stbir__calculate_memory(&info)==0);
    }
}

#endif

static void golden(void) {
    unsigned char input[32*32*4], output[32*32*4];
    uint64_t hash=UINT64_C(1469598103934665603);int channels,w,h,d,i,cases=0;
    for(i=0;i<(int)sizeof(input);i++)input[i]=(unsigned char)(i*37+11);
    for(channels=1;channels<=4;channels++)for(w=1;w<=17;w+=4)for(h=1;h<=17;h+=4)for(d=0;d<4;d++) {
        int ow=d&1?w+3:w,oh=d&2?h+3:h;
        assert(stbir_resize_uint8(input,w,h,0,output,ow,oh,0,channels));
        for(i=0;i<ow*oh*channels;i++){hash^=output[i];hash*=UINT64_C(1099511628211);}
        cases++;
    }
    printf("cases=%d hash=%016llx\n",cases,(unsigned long long)hash);
}
static void generic_golden(void) {
    static const int geometry[][4]={{3,5,11,7},{11,9,2,4},{1,1,3,3},{16,12,16,12},{6,13,5,1}};
    uint64_t hash=UINT64_C(1469598103934665603);
    int type,channels,filter,g,stride_mode,cases=0;
    for(type=0;type<4;type++)for(channels=1;channels<=4;channels++)for(filter=1;filter<=5;filter++)
    for(g=0;g<5;g++)for(stride_mode=0;stride_mode<3;stride_mode++) {
        int iw=geometry[g][0],ih=geometry[g][1],ow=geometry[g][2],oh=geometry[g][3];
        int size=stbir__type_size[type], in_stride=iw*channels*size+(stride_mode?8:0), out_stride=ow*channels*size+(stride_mode?8:0),x,y,c;
        unsigned char *in=calloc(ih,in_stride),*out=calloc(oh,out_stride),*ip=in,*op=out;
        assert(in && out);
        for(y=0;y<ih;y++)for(x=0;x<iw;x++)for(c=0;c<channels;c++) {
            int value=(y*37+x*11+c*7)%101, n=x*channels+c;void *row=in+y*in_stride;
            if(type==STBIR_TYPE_UINT8)((unsigned char*)row)[n]=(unsigned char)value;
            if(type==STBIR_TYPE_UINT16)((stbir_uint16*)row)[n]=(stbir_uint16)(value*600);
            if(type==STBIR_TYPE_UINT32)((stbir_uint32*)row)[n]=(stbir_uint32)value*1000000;
            if(type==STBIR_TYPE_FLOAT)((float*)row)[n]=(float)value/100;
        }
        if(stride_mode==2){ip+=in_stride*(ih-1);op+=out_stride*(oh-1);in_stride=-in_stride;out_stride=-out_stride;}
        assert(stbir_resize(ip,iw,ih,in_stride,op,ow,oh,out_stride,(stbir_datatype)type,channels,-1,0,
            STBIR_EDGE_CLAMP,STBIR_EDGE_CLAMP,(stbir_filter)filter,(stbir_filter)filter,STBIR_COLORSPACE_LINEAR,NULL));
        for(y=0;y<oh;y++)for(x=0;x<ow*channels*size;x++){hash^=op[y*out_stride+x];hash*=UINT64_C(1099511628211);}
        free(in);free(out);cases++;
    }
    printf("generic_cases=%d hash=%016llx\n",cases,(unsigned long long)hash);
}

int main(int argc,char**argv) {
    if(argc>1 && !strcmp(argv[1],"--golden")){golden();generic_golden();return 0;}
#ifndef GHOSTTY_BASELINE_TEST
    rejected_sizes();
#endif
    golden();generic_golden();puts("size and conversion checks passed");return 0;
}
