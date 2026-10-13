// r3_core_ctype.c
#include <stdint.h>
#include <ctype.h>
#ifndef _ISbit
#define _ISbit(bit) (1 << (bit))
enum
{
  _ISupper = _ISbit (0),        /* UPPERCASE.  */
  _ISlower = _ISbit (1),        /* lowercase.  */
  _ISalpha = _ISbit (2),        /* Alphabetic.  */
  _ISdigit = _ISbit (3),        /* Numeric.  */
  _ISxdigit= _ISbit (4),        /* Hexadecimal numeric.  */
  _ISspace = _ISbit (5),        /* Whitespace.  */
  _ISprint = _ISbit (6),        /* Printing.  */
  _ISgraph = _ISbit (7),        /* Graphical.  */
  _ISblank = _ISbit (8),        /* Blank (usually SPC and TAB).  */
  _IScntrl = _ISbit (9),        /* Control character.  */
  _ISpunct = _ISbit (10),       /* Punctuation.  */
  _ISalnum = _ISbit (11)        /* Alphanumeric.  */
};
#endif
// массив масок ctype из состава glibc (Little-Endian)
static const unsigned short _ctype_table[384] = {
    // [0...127]: Защитная зона для signed char и константы EOF (-1)
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,

    // [128...383]: Канонические 256 символов ASCII (сдвиг +128)
    0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200,
    0x0200, 0x0320, 0x0220, 0x0220, 0x0220, 0x0220, 0x0200, 0x0200,
    0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200,
    0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200, 0x0200,
    0x0160, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0,
    0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0,
    0x08d8, 0x08d8, 0x08d8, 0x08d8, 0x08d8, 0x08d8, 0x08d8, 0x08d8,
    0x08d8, 0x08d8, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0,
    0x04c0, 0x08d5, 0x08d5, 0x08d5, 0x08d5, 0x08d5, 0x08d5, 0x08c5,
    0x08c5, 0x08c5, 0x08c5, 0x08c5, 0x08c5, 0x08c5, 0x08c5, 0x08c5,
    0x08c5, 0x08c5, 0x08c5, 0x08c5, 0x08c5, 0x08c5, 0x08c5, 0x08c5,
    0x08c5, 0x08c5, 0x08c5, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x04c0,
    0x04c0, 0x08d6, 0x08d6, 0x08d6, 0x08d6, 0x08d6, 0x08d6, 0x08c6,
    0x08c6, 0x08c6, 0x08c6, 0x08c6, 0x08c6, 0x08c6, 0x08c6, 0x08c6,
    0x08c6, 0x08c6, 0x08c6, 0x08c6, 0x08c6, 0x08c6, 0x08c6, 0x08c6,
    0x08c6, 0x08c6, 0x08c6, 0x04c0, 0x04c0, 0x04c0, 0x04c0, 0x0200,
    // [352...383]: Расширенная зона UTF-8 (занулена для локали "C")
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
static const unsigned short *const ptable = _ctype_table + 128;
const unsigned short **__ctype_b_loc(void) {
	return (void *)&ptable;
}
