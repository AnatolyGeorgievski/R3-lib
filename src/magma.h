#ifndef MAGMA_H
#define MAGMA_H
#include <stdint.h>
// Список функций необходимых для поддержки протокола CRISP
// Зашифровывание блока
uint64_t magma_encrypt(const uint32_t *Key, uint64_t v);
// Расшифровывание блока
uint64_t magma_decrypt(const uint32_t *Key, uint64_t v);
// Развертывание ключа из сетевого представления
void 	 magma_ekb    (uint32_t* K, const uint8_t *Key, int klen, int ekb);
// Режим гаммирования
void	 magma_ctr    (const uint32_t *Key, uint32_t iv, uint8_t* data, size_t len);
// Режим выработки имитовставки
uint64_t magma_cmac   (const uint32_t *Key, uint8_t *iv, size_t ivlen, uint8_t* data, size_t dlen);
// Вращение ключа - периодическая смена ключа
void	 magma_ACPKM  (uint32_t *Key);
// Экспорт ключа
void 	 magma_KExp15(uint8_t* data, int klen,
	uint8_t* key_exp_mac, uint8_t* key_exp_enc, uint8_t* iv);
// Импорт ключа
int 	 magma_KImp15(uint8_t* data, int klen,
	uint8_t* key_exp_mac, uint8_t* key_exp_enc, uint8_t* iv);
#endif