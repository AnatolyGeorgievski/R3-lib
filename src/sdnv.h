#ifndef SDNV_H
#define SDNV_H
/*! \file sdnv.h — SDNV OID + восстановление имени из quark-шаблона
 *
 *  Стабильный ABI (не менять):
 *    sdnv_decode / sdnv_encode
 *
 *  Имя в кэше/на wire:
 *    quark(template) + SDNV(idx)…   template из таблицы quarks (JSON/MCP/ls)
 *  Восстановление:
 *    tmpl = g_quark_to_string(q);
 *    sdnv_expand(buf, max, tmpl, idx_sdnv);
 */
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

uint64_t  sdnv_decode(uint64_t data, uint32_t *value);
uint8_t  *sdnv_encode(uint8_t *pdu, uint32_t value);

/** Подставить idx из SDNV-потока в шаблон с * и [*].
 *  tmpl: "weight.attn.*.*" | "labuda[*]" | "config_${name}.conf" (* только числовые)
 *  data: LE-поток байт, как после sdnv_encode цепочки idx (без quark).
 *  \return длина строки или -1 */
int sdnv_expand(char *out, size_t out_max, const char *tmpl, uint64_t data);

/** Упаковать только индексы в uint64 LE (для кэша рядом с GQuark).
 *  \return упакованный поток; 0 если не влезло в 8 байт */
uint64_t sdnv_idx_pack(const uint32_t *idx, int nidx);

#ifdef __cplusplus
}
#endif
#endif
