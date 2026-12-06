/*! \file png.c — Freestanding Ring-3 PNG Image Decoder & Adler-32 Engine
    [RFC 2083] PNG: Portable Network Graphics, March 1997
    https://ietf.org
*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "huffman.h"

#define ADLER_PRIME 65521
#define ADLER_MASK  0xFFFFUL

#define mod65521(x) ((x) - 0xFFF1*(unsigned long)(((x)*0x80078071ULL)>>47))

/**
 * @brief Высокоэффективная кроссплатформенная реализация Adler-32 [RFC1950].
 *        Использует параллельное накопление сумм и неполное редуцирование.
 */
static uint32_t ADLER32_update(uint32_t adler, uint8_t *p, size_t len)
{
	uint32_t  s1 = (adler      ) & ADLER_MASK;
	uint32_t  s2 = (adler >> 16) & ADLER_MASK;

    inline uint8_t* adler_sum_4(uint8_t *p, uint32_t n){
        s2+=s1*n;
        uint32_t a1=0, a2=0, a3=0;
        do {
           a3 += a1;
           a1 += p[0]   + p[1]   + p[2]   + p[3];
           a2 += p[0]*3 + p[1]*2 + p[2]*1 + p[3]*0;
           p+=4;
        } while ((n-=4)>0);
        s2+=a3*4 + a2 + a1;
        s1+=a1;
        return p;
    }

    inline uint8_t* adler_sum_2(uint8_t *p, uint32_t n){
        s2+=s1*n;
        uint32_t a1=0, a2=0, a3=0;
        do {
           a3 += a1;
           a1 += p[0]   + p[1];
           a2 += p[0]*1 + p[1]*0;
           p+=2;
        } while ((n-=2)>0);
        s2+=a3*2 + a2 + a1;
        s1+=a1;
        return p;
    }

    const int N=12;
    const int L=2;
    int blocks = len>>N;
    if(blocks) {
        uint32_t a1=0, a2=0, a3=0;
        do {
            s2+=s1<<N;
            s2-= (s2>>16)*0xFFF1u;
            int n = 1<<N;
            do {
               a3 += a1;
               int i;
               for (i=0; i<L; i++) {
                    a1 += p[i];
                    a2 += p[i]*(L-i-1);
               }
               p+=L;
            } while ((n-=L)>0);
            a1-= (a1>>16)*0xFFF1u;
            a2-= (a2>>16)*0xFFF1u;
            a3-= (a3>>16)*0xFFF1u;
        } while(--blocks);
        s2+=a3*L + a2 + a1;
        s1+=a1;
        s1-= (s1>>16)*0xFFF1u;
        s2-= (s2>>16)*0xFFF1u;
    }

    int n = len &((1<<N)-1);
    if(n) {
        s2+=s1*n;
        do {
            s1 += p[0];
            s2 += p[0]*n;
            p++;
        } while (--n);
    }

    s1 = mod65521(s1);
    s2 = mod65521(s2);
    return (s2 << 16) | s1;
}

#define BE32(x) __builtin_bswap32(x)
static const uint8_t magic[] = {137, 80, 78, 71, 13, 10, 26, 10};

struct _PNG_Hdr {
    uint32_t width;
    uint32_t height;
    uint8_t bit_depth;
    uint8_t color_type;
    uint8_t compression;
    uint8_t filter;
    uint8_t interlace;
};

static size_t png_image_size(struct _PNG_Hdr *hdr){
    unsigned n_bits = (hdr->bit_depth);
    switch (hdr->color_type) {
    case 0: n_bits = 1*(hdr->bit_depth); break;
    case 2: n_bits = 3*(hdr->bit_depth); break;
    case 4: n_bits = 2*(hdr->bit_depth); break;
    case 6: n_bits = 4*(hdr->bit_depth); break;
    case 3:
    default:
        break;
    }
    return BE32(hdr->width)*BE32(hdr->height)*n_bits/8;    
}

struct _PNG_Hdr *png_header(uint8_t *src, size_t s_len){
    if (__builtin_memcmp(src, magic, 8)!=0) return NULL;
    src+=8;
    struct _PNG_Hdr *hdr = NULL;
    uint8_t *s_end = src+s_len;
    while(src<s_end) {
        uint32_t length = BE32(*(uint32_t *)src); src+=4;
        char *ctype  = (char*)src; src+=4;
        uint8_t *cdata  = src; src+=length;

        if (src>s_end) break;
        if (strncasecmp(ctype,"ihdr", 4)==0) {
            hdr = (void*)cdata;
            printf ("\twidth=%d height=%d bits=%d colors=%d compression=%d\n", BE32(hdr->width), BE32(hdr->height),
                    hdr->bit_depth, hdr->color_type, hdr->compression);
            return hdr;
        }
    }
    return NULL;
}

int png_to_image(uint8_t *src, size_t s_len)
{
    if (__builtin_memcmp(src, magic, 8)!=0) return -1;
    struct _PNG_Hdr *hdr = NULL;
    int chunk=0;
    uint8_t *s_end = src+s_len;
    src+=8;
    if(1) printf("PNG:\n");

    uint8_t *dst=NULL;
    uint8_t *idata = malloc(s_len - sizeof(struct _PNG_Hdr));
    deflate_t ctx ={0};
    size_t d_size = 0;
    while(src<s_end) {
        uint32_t length = BE32(*(uint32_t *)src); src+=4;
        char *ctype  = (char*)src; src+=4;
        uint8_t *cdata  = src; src+=length;
        if (src>s_end) break;
        uint32_t crc    = BE32(*(uint32_t *)(src)); src+=4;
        if (crc != crc32_from_block(cdata-4, length+4)) {
            if (idata) free(idata);
            if (dst) free(dst);
            return -1;
        }
        if (1) printf ("%-.*s crc=%08X  len=%d\n", 4, ctype, crc, length);
        if (strncasecmp(ctype,"idat", 4)==0) {
            if (chunk==0){
                printf("\tchunk compression=%x flags=%x\n", cdata[0], cdata[1]);
            } 
            int offs = chunk==0?2:0;
            chunk++;
            __builtin_memcpy(idata + d_size, cdata+offs, length-offs);
            d_size += length-offs;
        } else
        if (strncasecmp(ctype,"iend", 4)==0) {
            ctx.s_end = idata;
            size_t d_len = 0;
            do {
                size_t chunk_size = (size_t)(deflate(dst+d_len, ctx.s_end, (size_t)(d_size- 4 - (ctx.s_end - idata)), &ctx)-(dst+d_len));
                d_len+=chunk_size;
            } while (d_size- 4 > (size_t)(ctx.s_end - idata));
            uint32_t adler = ADLER32_update(1, dst, d_len);
            uint32_t adler2= BE32(*(uint32_t *)(idata+d_size-4));
            printf("\tcompression =%1.2f%%\n", (float)(d_size-4)*100.f/(d_len));
            if(adler==adler2)
                printf("ADLER32 Check sum ..ok  %08X, len=%zd\n", adler, d_len);
            else
                printf("ADLER32 Check sum ..fail %08X!=%08X, len=%zd/%zd\n", adler, adler2, d_len, png_image_size(hdr));
            break;
        } else 
        if (strncasecmp(ctype,"ihdr", 4)==0) {
            hdr = (void*)cdata;
            if (dst==NULL) {
                printf ("\twidth=%d height=%d bits=%d colors=%d compression=%d\n", BE32(hdr->width), BE32(hdr->height),
                        hdr->bit_depth, hdr->color_type, hdr->compression);
                size_t isize = png_image_size(hdr);
                dst = malloc(isize+2048);
            }
        } else
        if (strncasecmp(ctype,"sbit", 4)==0) 
        {
            if (hdr) switch (hdr->color_type) {
            case 0: printf("\t(%hhd)\n", cdata[0]); break;
            case 4: printf("\t(%hhd,%hhd)\n", cdata[0],cdata[1]); break;
            case 2: printf("\t(%hhd,%hhd,%hhd)\n", cdata[0],cdata[1],cdata[2]); break;
            case 6: printf("\t(%hhd,%hhd,%hhd,%hhd)\n", cdata[0],cdata[1],cdata[2],cdata[3]); break;
            default: break;
            }
        } else 
        if (strncasecmp(ctype,"tEXt", 4)==0) {
            int len = (int)strlen((char*)cdata)+1;
            printf("\t%s: %-.*s\n", (char*)cdata, (int)(length-len), (char*)cdata+len);
        } else
        if (strncasecmp(ctype,"zTXt", 4)==0) {
            printf("\t%s: %s\n", (char*)cdata, "...");
        }
    }
    if (idata) free(idata);
    if (dst) free(dst);
    return 0;
}

#if defined(TEST_PNG)
static int _get_contents(char* filename, char** contents, size_t *length, void* error)
{
    struct stat     statbuf;
    int res = stat(filename, &statbuf);
    if (res==0) {
        char* data = malloc(statbuf.st_size);
        FILE * f = fopen(filename, "rb");
        if (f!=NULL) {
            *length = fread(data,1,statbuf.st_size, f);
            *contents = data;
            fclose(f);
        }
    }
    return res==0;
}
int main(int argc, char*argv[])
{
    char* filename = "test.png";
    for (int i=1; i<argc;i++) {
        uint8_t *contents=NULL;
        size_t length=0;
        filename = argv[i];
        if (_get_contents(filename, (char**)&contents, &length, NULL)){
            png_to_image(contents, length);
            free(contents);
        }
    }
    return 0;
}
#endif