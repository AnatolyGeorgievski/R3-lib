#include <glib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hmac.h"

struct _UserPasswd {
    char* pass;
    int16_t len;
    int16_t type;
    char* name;
};
/**
 * @brief Декодирует строку {SSHA256}BASE64... в бинарный буфер [Хэш(32 байта) + Соль]
 */
void passwd_ssha256(UserPasswd_t* passwd)
{
    if (!passwd || passwd->len <= 9) return;

    int len = passwd->len - 9;
    uint8_t* data = (uint8_t*)passwd->pass;

    passwd->pass = g_slice_alloc0(((len * 3) >> 2) + 4);
    passwd->len  = (int16_t)(base64_dec((uint8_t*)passwd->pass, data + 9, len) - (uint8_t*)passwd->pass);
    passwd->type = MD_SHA256;
}

/**
 * @brief Проверка пароля строго по схеме Salted SHA-256
 * @return 1 если пароль совпал, 0 в противном случае
 */
int passwd_check(UserPasswd_t* passwd, const char* password)
{
    if (!passwd || !passwd->pass || !password || passwd->type != MD_SHA256) {
        return 0;
    }

    const MDigest* md = digest_select(passwd->type);
    if (!md) return 0;

    int salt_len = passwd->len - md->hash_len;
    if (__builtin_expect(salt_len > 0, 1)) {
        const uint8_t* salt = (const uint8_t*)passwd->pass + md->hash_len;
        uint8_t tag[md->hash_len];
        int pass_len = (int)__builtin_strlen(password);

        ssha(md, tag, md->hash_len, (const uint8_t*)password, (unsigned)pass_len, salt, (unsigned)salt_len);

        return __builtin_memcmp(tag, passwd->pass, md->hash_len) == 0;
    }

    return 0;
}

static void trim_end(char *s)
{
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ' || s[n - 1] == '\t'))
        s[--n] = 0;
}

void *passwd_load(const char *path)
{
    if (!path) return NULL;
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    GSList *list = NULL;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\0') continue;
        char *colon = strchr(p, ':');
        if (!colon || colon == p) continue;
        char *hash = strstr(colon + 1, "{SSHA256}");
        if (!hash) continue;
        trim_end(hash);
        size_t hlen = strlen(hash);
        if (hlen < 10 || hlen > 400) continue;
        size_t nlen = (size_t)(colon - p);
        if (nlen == 0 || nlen > 64) continue;
        UserPasswd_t *u = g_slice_alloc0(sizeof *u);
        u->name = g_malloc(nlen + 1);
        memcpy(u->name, p, nlen);
        u->name[nlen] = 0;
        char *text = g_malloc(hlen + 1);
        memcpy(text, hash, hlen + 1);
        u->pass = text;
        u->len = (int16_t)hlen;
        passwd_ssha256(u);
        g_free(text);
        if (u->type != MD_SHA256) {
            g_free(u->name);
            g_slice_free1(sizeof *u, u);
            continue;
        }
        list = g_slist_append(list, u);
    }
    fclose(f);
    return list;
}

int passwd_list_check(void *users, const char *name, const char *password)
{
    if (!users || !name || !password) return 0;
    for (GSList *p = users; p; p = p->next) {
        UserPasswd_t *u = p->data;
        if (u && u->name && strcmp(u->name, name) == 0)
            return passwd_check(u, password);
    }
    return 0;
}

int passwd_names(const char *path)
{
    void *users = passwd_load(path);
    if (!users) return 0;
    int n = 0;
    for (GSList *p = users; p; p = p->next) {
        UserPasswd_t *u = p->data;
        if (u && u->name) {
            printf("%s\n", u->name);
            n++;
        }
    }
    return n;
}
