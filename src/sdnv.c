#include <stdint.h>
#include "sdnv.h"

/*! \brief декодирование OID 

[RFC 6256] "Using SDNVs" 3.2.  Decoding Algorithm:

o  (Initial Step) Set the result to 0.  Set an index to the first
      byte of the encoded SDNV.

o  (Recursion Step) Shift the result left 7 bits.  Add the low-order
      7 bits of the value at the index to the result.  If the high-order
      bit under the pointer is a 1, advance the index by one byte within
      the encoded SDNV and repeat the Recursion Step, otherwise return
      the current value of the result.
*/
uint64_t sdnv_decode(uint64_t data, uint32_t* value)
{
	uint8_t msb;
	uint32_t v = 0;
	do {
		v = (v<<7)|(data&0x7F);
		msb = data&0x80;
		data>>=8; 
	} while (msb);
	*value = v; 
	return data;
}
/*! \brief кодирование идентификатора OID */
uint8_t* sdnv_encode(uint8_t *pdu, uint32_t value){
	do {
		*pdu++ = value&0x7F | ((value>>7)?0x80:0);
	} while ((value>>=7)!=0);
	return pdu;
	
}

/* --- имя: template + SDNV(idx) --- */

static int _put_num(char *out, size_t max, size_t *off, uint32_t v)
{
	char rev[12];
	int r = 0;
	if (v == 0)
		rev[r++] = '0';
	else
		while (v) {
			rev[r++] = (char)('0' + (v % 10));
			v /= 10;
		}
	if (*off + (size_t)r >= max)
		return -1;
	while (r--)
		out[(*off)++] = rev[r];
	return 0;
}

int sdnv_expand(char *out, size_t out_max, const char *tmpl, uint64_t data)
{
	if (!out || out_max == 0 || !tmpl)
		return -1;
	size_t off = 0;
	const char *p = tmpl;

	while (*p) {
		/* [*] → decimal from SDNV */
		if (p[0] == '[' && p[1] == '*' && p[2] == ']') {
			uint32_t v = 0;
			data = sdnv_decode(data, &v);
			if (_put_num(out, out_max, &off, v) < 0)
				return -1;
			p += 3;
			continue;
		}
		/* lone * (segment) → decimal */
		if (*p == '*' && (p == tmpl || p[-1] == '.') &&
		    (p[1] == 0 || p[1] == '.' || p[1] == '{')) {
			uint32_t v = 0;
			data = sdnv_decode(data, &v);
			if (_put_num(out, out_max, &off, v) < 0)
				return -1;
			p++;
			continue;
		}
		/* skip .{brace…} group — not expanded here (resource layer) */
		if (p[0] == '.' && p[1] == '{') {
			const char *q = p + 2;
			while (*q && *q != '}') q++;
			if (*q == '}') {
				p = q + 1;
				continue;
			}
		}
		if (off + 1 >= out_max)
			return -1;
		out[off++] = *p++;
	}
	out[off] = 0;
	return (int)off;
}

uint64_t sdnv_idx_pack(const uint32_t *idx, int nidx)
{
	uint8_t buf[8];
	uint8_t *p = buf;
	uint8_t *end = buf + 8;
	for (int i = 0; i < nidx; i++) {
		uint8_t *n = sdnv_encode(p, idx[i]);
		if (n > end)
			return 0;
		p = n;
	}
	uint64_t out = 0;
	for (size_t i = 0; i < (size_t)(p - buf) && i < 8; i++)
		((uint8_t *)&out)[i] = buf[i];
	return out;
}
