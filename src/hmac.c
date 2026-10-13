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
int digest_verify(const MDigest* md, const uint8_t * tag, unsigned int tlen, const uint8_t * msg, unsigned int mlen)
{
    uint8_t hash[md->hash_len] __attribute__((aligned(16)));
    digest(md, hash, md->hash_len, msg, mlen);
    return __builtin_memcmp(hash, tag, md->hash_len)==0;
}

/*! \brief Salted secure hash algorithm
формат представления паролей в LDAP и passwd
    "{SSHA}"+Base64.encode(SHA1('secret'+'salt')+'salt')
    */
void ssha(const MDigest* md, uint8_t * tag, unsigned int tlen, const uint8_t * msg, unsigned int mlen, const uint8_t * salt, unsigned int slen)
{
    void* ctx = __builtin_alloca(md->ctx_size);
    md->init   (ctx);
    md->update (ctx, msg,  mlen);
    md->update (ctx, salt, slen);
    md->final  (ctx, tag,  tlen);

}
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#define PAGE_SIZE 0x1000
/**
 * @brief Хэширование файла в потоковом режиме до EOF (конца файла) без явного указания размера.
 */
static int hash_file(const MDigest* md, int fildes, uint8_t* hash) {
    uint8_t data[PAGE_SIZE] __attribute__((aligned(16)));
    void* ctx = __builtin_alloca(md->ctx_size);
    md->init(ctx);
    
    ssize_t n;
    /* Читаем порциями по PAGE_SIZE, пока read не вернет 0 (EOF) или ошибку (< 0) */
    while ((n = read(fildes, data, PAGE_SIZE)) > 0) {
        md->update(ctx, data, (size_t)n);
    }
    
    md->final(ctx, hash, md->hash_len);
    return (n < 0) ? -1 : 0; /* Возвращаем -1, если read завершился ошибкой */
}
#if 0
int hash_file(const MDigest* md, int fildes, off_t size, uint8_t* hash){

    uint8_t data[PAGE_SIZE] __attribute__((aligned(16)));
    void* ctx = __builtin_alloca(md->ctx_size);
    md->init(ctx);
    off_t offs = 0;
    while ((size - offs) > PAGE_SIZE ) {
        size_t n = read(fildes, data, PAGE_SIZE);
        md->update(ctx, data, n);
        offs += n;
    }
    int n = read(fildes, data, size-offs);
    md->update(ctx, data, n);
    md->final (ctx, hash, md->hash_len);
    return 0;
}
#endif
/*
int hash_file_data(const MDigest* md, FILE* fp, uint8_t* data, off_t size, size_t chunk_sz, uint8_t* hash){
    void* ctx = __builtin_alloca(md->ctx_size);
    md->init(ctx);
    off_t offs = 0;
    while ((size - offs) > chunk_sz ) {
        size_t n = fread(data, 1u, chunk_sz, fp);
        md->update(ctx, data, n);
        data += n;
        offs += n;
    }
    int n = fread(data, 1u, size-offs, fp);
    md->update(ctx, data, n);
    md->final (ctx, hash, md->hash_len);
    return 0;
}
*/
static GSList* digest_list = NULL;
void digest_register(const MDigest* md) {
    digest_list = g_slist_append(digest_list, (void*)md);
}
static void __attribute__((destructor)) digest_fini() {
    g_slist_free(digest_list); digest_list=NULL;
}
/*! \brief выбор хеш-функции по идентификатору  */
const MDigest* digest_select(int id) {
    GSList* list = digest_list;
    while(list){
        const MDigest* md = list->data;
        if (md->id == id) return md;
        list = list->next;
    }
    return NULL;
}

// Векторная функция bin2hex
typedef uint8_t v16u8 __attribute__ ((vector_size (16)));
typedef uint8_t v32u8 __attribute__ ((vector_size (32)));
// Анонимный union для безопасного и переносимого объединения векторов
union v32_caster {
    v32u8 v32;
    v16u8 v16[2];
};

static inline v32u8 bin2hex_vec(v16u8 in) {
    const v16u8 ascii_table = (v16u8){
        '0', '1', '2', '3', '4', '5', '6', '7',
        '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'
    };

    v16u8 low_nibbles  = in & 0x0F;
    v16u8 high_nibbles = (in >> 4) & 0x0F;

    // Маска для получения порядка чередования: High0, Low0, High1, Low1...
    // Индексы 0..15 берутся из high_nibbles, индексы 16..31 — из low_nibbles
    const v32u8 shuffle_mask = (v32u8){
        0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23,
        8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31
    };

    // 1. Безопасно склеиваем два v16u8 в один v32u8 через union
    union v32_caster caster_indices;
    caster_indices.v16[0] = high_nibbles;
    caster_indices.v16[1] = low_nibbles;
    v32u8 combined_indices = caster_indices.v32;

    // 2. Расставляем нибблы по местам с помощью стандартного __builtin_shuffle
    v32u8 final_indices = __builtin_shuffle(combined_indices, shuffle_mask);

    // 3. Дублируем таблицу ASCII до 32 байт через union
    union v32_caster caster_table;
    caster_table.v16[0] = ascii_table;
    caster_table.v16[1] = ascii_table;
    v32u8 extended_table = caster_table.v32;
    
    // 4. Финальная подстановка (каждый индекс превращается в ASCII символ)
    return __builtin_shuffle(extended_table, final_indices);
}

// Используется для проверки файлов
int applet_sha256sum(int argc, char** argv) {
    const MDigest* md = digest_select(MD_SHA256);
    if (!md || argc<2) return -1;
    
    // Выравнивание погранично важно для векторных операций (16 байт)
    uint8_t hash[md->hash_len] __attribute__((aligned(16)));
    
    int fildes = open(argv[1], O_RDONLY);
    if (fildes<0) return -1;
    hash_file(md, fildes, hash);
    
    // Создаем буфер под ASCII строку (64 символа + '\n') с выравниванием 32 байта
    uint8_t ascii_out[65] __attribute__((aligned(32)));
    // Конвертируем обе части через ARM Neon / GCC vector extensions
    *(v32u8*)&ascii_out[0]  = bin2hex_vec(*(v16u8*)&hash[ 0]);
    *(v32u8*)&ascii_out[32] = bin2hex_vec(*(v16u8*)&hash[16]);
    
    // Добавляем символ новой строки и имя файла (как в оригинальном sha256sum)
    ascii_out[64] = '\n';
    // Быстрый вывод хэша в stdout
    write(STDOUT_FILENO, ascii_out, 65);
    close(fildes);
    return 0;
}
#include "r3_module.h"
MODULE("sha256sum",   applet_sha256sum);
__attribute__((weak)) int main(int argc, char **argv) {
	return applet_sha256sum(argc, argv);
}