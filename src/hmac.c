// \file hmac.c
#include <stdint.h>
#include <stddef.h>
#include <glib.h>
#include "hmac.h"

/*! \brief message digest
 */
void digest(const MDigest* md, uint8_t * tag, unsigned int tlen, const uint8_t * msg, unsigned int mlen)
{
    void* ctx = __builtin_alloca(md->ctx_size);
    md->init   (ctx);
    md->update (ctx, msg, mlen);
    md->final  (ctx, tag, tlen);
//    _aligned_free(ctx);
}
#include <stdio.h>
int hash_file(const MDigest* md, FILE* fp, off_t size, uint8_t* hash){
    uint8_t data[0x400];
    void* ctx = __builtin_alloca(md->ctx_size);
    md->init(ctx);
    off_t offs = 0;
    while ((size - offs) > 0x400 ) {
        int n = fread(data, 1u, 0x400u, fp);
        md->update(ctx, data, n);
        offs += n;
    }
    int n = fread(data, 1u, size-offs, fp);
    md->update(ctx, data, n);
    md->final (ctx, hash, md->hash_len);
    return 0;
}

static GSList* digest_list = NULL;
void digest_register(const MDigest* md) {
    digest_list = g_slist_append(digest_list, (void*)md);
}
static void __attribute__((destructor)) digest_fini() {
    g_slist_free(digest_list); digest_list=NULL;
}
/*! \brief выбор хеш-функции по идентификатору
 */
const MDigest* digest_select(int id) {
    GSList* list = digest_list;
    while(list){
        const MDigest* md = list->data;
        if (md->id == id) return md;
        list = list->next;
    }
    return NULL;
}

