/*! \defgroup _uuid Глобально уникальный идентификатор UUID
\see RFC 4122 A Universally Unique IDentifier (UUID) URN Namespace, 2005
\see RFC 2141 URN Syntax, 1997

Сборка приложения
# gcc -luuid -o uuid src/uuid.c
struct uuid {
        uint32_t        time_low;
        uint16_t        time_mid;
        uint16_t        time_hi_and_version;
        uint8_t         clock_seq_hi_and_reserved;
        uint8_t         clock_seq_low;
        uint8_t         node_addr[6];
};
    \{
 */
#include <stdio.h>
#include <stdlib.h>
#include <uuid/uuid.h>

static inline char ch2hex(unsigned char ch)
{
    return ch>=10? ch-10+'A': ch+'0';
}
/*! \brief Генерация строки уникального идентификатора 

    Записывает в строку UUID 36 символов+\0
 */
void uuid_string(char *buf)
{
    uuid_t u;
    uuid_generate_random(u);
    /* reversion 0b10 */
    u[8] = (u[8] & 0x3F) | 0x80;
    /* version 4 : random generation */
    u[6] = (u[6] & 0x0F) | 0x40;
//    const char m[] = "xxx-x-x-x-xxxxxx"; 1110 1010 1011 1111;
    const unsigned int m = 0xFD57;
    int i;
    for (i=0; i<16; i++) { 
        *buf++=ch2hex((u[i]>>4)&0xF);
        *buf++=ch2hex((u[i]   )&0xF);
        if ((m & (0x1U<<i))==0) *buf++='-';
    }
    *buf = '\0';
    uuid_clear(u);
}
//! \}
#ifdef DEBUG_UUID
int main(int argc, char **argv)
{
    uuid_t u; 
    uuid_generate_random(u);
    /* reversion 0b10 */
    u[8] = (u[8] & 0x3F) | 0x80;
    /* version 4 : random generation */
    u[6] = (u[6] & 0x0F) | 0x40;
    if (argc > 1)
        fwrite(u, 1, 16, stdout);
    else {
        int i;
        const char m[] = "xxx-x-x-x-xxxxxx";
        for (i=0; i<16; i++) { 
            printf("%02X", u[i]); 
            if (m[i] != 'x') putchar(m[i]);  
        }
/*
        char buffer[37];
        uuid_unparse(u, buffer);
        puts(buffer); 
*/
    }
    uuid_clear(u);

    return 0;
}
#endif

