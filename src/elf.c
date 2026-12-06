/*!
	\defgroup _elf_ ELF32/ELF64 file format 
	\{
При сборке с ключом TEST_ELF получаем инструмент для просмотра структуры elf-файлов.
Задачи:
1. Динамическая линковка



http://www.skyfree.org/linux/references/ELF_Format.pdf
https://static.docs.arm.com/ihi0044/g/aaelf32.pdf

https://github.com/ARM-software/abi-aa/releases
https://github.com/ARM-software/abi-aa/tree/main/aaelf32

\see [] http://www.sco.com/developers/devspecs/

The file format for libraries of linkable files is the ar format described in [BSABI32].

.. glibc/elf/elf.h
.. glibc/elf/elf.h
include/elf.h -- входит в число стандартных хидеров

Сборка для тестирования
$ gcc -DTEST_ELF -I. -o elf.exe r3core/elf.c r3core/r3_args.c
$ ./elf.exe -a -i r3core/malloc.o
Дизассемблер
$ arm-none-eabi-objdump.exe -d a.out
$ arm-none-eabi-readelf.exe -a a.out

Для отладки сохраняем ELF перемещаемый от всего проекта и сравниваем результат
$ arm-none-eabi-ld -T device/SH29COL8/stm32f301x8.ld device/SH29COL8/startup_stm32f301x8.o main.o -r

Тест перемещений
8000178:       dc0e            bgt.n   8000198
8000194:       d1eb            bne.n   800016e
80001b0:       e7ed            b.n     800018e
80001da:       d804            bhi.n   80001e6
80001dc:       f7ff ffef       bl      80001be
80001f0:       f200 846a       bhi.w   8000ac8
8003196:       f002 f925       bl      80053e4
80031b2:       f001 fa49       bl      8004648
80031be:       f000 f93d       bl      800343c
80031fe:       d108            bne.n   8003212
800320e:       f003 f8ff       bl      8006410

[AAPCS32]	6.3.1 Use of IP by the linker
Both the Arm- and Thumb-state BL instructions are unable to address the full 32-bit address space, so it may be
necessary for the linker to insert a veneer between the calling routine and the called subroutine. Veneers may also be
needed to support Arm-Thumb inter-working or dynamic linking. Any veneer inserted must preserve the contents of all
registers except IP (r12) and the condition code flags; a conforming program must assume that a veneer that alters IP
may be inserted at any branch instruction that is exposed to a relocation that supports inter-working or long branches.
	\note
R_ARM_CALL, R_ARM_JUMP24, R_ARM_PC24, R_ARM_THM_CALL, R_ARM_THM_JUMP24 and
R_ARM_THM_JUMP19 are examples of the ELF relocation types with this property. See AAELF32 for full details
*/
/*!
.bss
    Uninitialized data that contribute to the program's memory image. By definition, the system initializes the data with zeros when the program begins to run. The section occupies no file space, as indicated by the section type SHT_NOBITS.
.comment
    Comment information, typically contributed by the components of the compilation system. This section can be manipulated by mcs(1).
.data, .data1
    Initialized data that contribute to the program's memory image.
.dynamic
    Dynamic linking information. See Dynamic Section for details.
.dynstr
    Strings needed for dynamic linking, most commonly the strings that represent the names associated with symbol table entries.
.dynsym
    Dynamic linking symbol table. See Symbol Table Section for details.
.fini
    Executable instructions that contribute to a single termination function for the executable or shared object containing the section. See Initialization and Termination Routines for details.
.fini_array
    An array of function pointers that contribute to a single termination array for the executable or shared object containing the section. See Initialization and Termination Routines for details.
.got
    The global offset table. See Global Offset Table (Processor-Specific) for details.
.hash
    Symbol hash table. See Hash Table Section for details.
.init
    Executable instructions that contribute to a single initialization function for the executable or shared object containing the section. See Initialization and Termination Routines for details.
.init_array
    An array of function pointers that contributes to a single initialization array for the executable or shared object containing the section. See Initialization and Termination Routines for details.
.interp
    The path name of a program interpreter. See Program Interpreter for details.
.note
    Information in the format described in Note Section.
.note.gnu.property
	$ readelf -n имя_файла
.note.gnu.build-id` в файлах формата ELF (Executable and Linkable Format) 
	содержит уникальный идентификатор сборки (Build ID). Этот идентификатор генерируется компилятором 
	или линковщиком (например, ld) во время компиляции бинарного файла.
.plt
    The procedure linkage table. See Procedure Linkage Table (Processor-Specific) for details.
.preinit_array

    An array of function pointers that contribute to a single pre-initialization array for the executable or shared object containing the section. See Initialization and Termination Routines for details.
.rela
    Relocations that do not apply to a particular section. One use of this section is for register relocations. See Register Symbols for details.
.relname, .relaname
    Relocation information, as Relocation Sections describes. If the file has a loadable segment that includes relocation, the sections' attributes include the SHF_ALLOC bit. Otherwise, that bit is off. Conventionally, name is supplied by the section to which the relocations apply. Thus, a relocation section for .text normally will have the name .rel.text or .rela.text.
.rodata, .rodata1
    Read-only data that typically contribute to a non-writable segment in the process image. See Program Header for details.
.shstrtab
    Section names.
.strtab
    Strings, most commonly the strings that represent the names associated with symbol table entries. If the file has a loadable segment that includes the symbol string table, the section's attributes include the SHF_ALLOC bit. Otherwise, that bit is turned off.
.symtab
    Symbol table, as Symbol Table Section describes. If the file has a loadable segment that includes the symbol table, the section's attributes include the SHF_ALLOC bit. Otherwise, that bit is turned off.
.symtab_shndx
    This section holds the special symbol table section index array, as described by .symtab. The section's attributes will include the SHF_ALLOC bit if the associated symbol table section does. Otherwise, that bit is turned off.
.tbss
    This section holds uninitialized thread-local data that contribute to the program's memory image. By definition, the system initializes the data with zeros when the data is instantiated for each new execution flow. The section occupies no file space, as indicated by the section type, SHT_NOBITS. See Chapter 8, Thread-Local Storage for details.
.tdata, .tdata1
    These sections hold initialized thread-local data that contribute to the program's memory image. A copy of its contents is instantiated by the system for each new execution flow. See Chapter 8, Thread-Local Storage for details.
.text
    The text or executable instructions of a program.

*/
#include <inttypes.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "elf.h"
#include "r3_runtime.h"

#define EI_MAGIC (0x464C457F) // Little endian

/*! \brief Структура хеш */
typedef struct _ElfHash ElfHash_t;
typedef struct _ElfGnuHash ElfGnuHash_t;
struct _ElfHash {
	uint32_t nbucket;
	uint32_t nchain;
	uint32_t bucket[0];// два массива подряд =nbucket+nchain
};
struct _ElfGnuHash {
	uint32_t nbuckets;      // количество buckets
	uint32_t symoffset;     // индекс первого символа, участвующего в хеше
	uint32_t bloom_size;    // размер bloom-фильтра (в словах)
	uint32_t bloom_shift;   // сдвиг для второго бита bloom
	uint32_t bloom[0];
	// дальше в памяти подряд:
	// uint32_t bloom[bloom_size]; 
	// uint32_t buckets[nbuckets]; -- buckets = bloom+bloom_size;
	// uint32_t chains[];          -- chains  = buckets + nbuckets
};

/*! \brief Расчет ключа для Хеш таблицы символов динамической линковки 
 Функция определена в http://www.sco.com/developers/devspecs/gabi41.pdf
 */
static uint32_t elf_hash(const char *name)
{
	uint32_t h = 0;
	while (*name != '\0'){
		h = (h << 4) + *name++;
		uint32_t g = (h & 0xF0000000UL);
		if (g) {
			h ^=  g >> 24;
		}
		h &= ~g;
	}
	return h;
}
/*! \brief GNU Hash function \see g_str_hash() */
static uint32_t elf_gnu_hash(const char *name) {
    uint32_t h = 5381;
    while (*name)
        h = h * 33 + (unsigned char)*name++;
    return h;
}
#define STN_UNDEF 0
/*! \brief Найти символ с использованием хеш таблиц
	\return возвращает индекс в таблице символов .symtab/.dyntab или STN_UNDEF=0
 */
static Elf32_Addr elf32_hashtable_lookup(const ElfHash_t *htable, const char *name, Elf32_Sym* dynsym, const char* dynstr)
{
	uint32_t key = elf_hash(name);
	uint32_t y = htable->bucket[key % htable->nbucket];// первая таблица по хешам
	const uint32_t *chain = htable->bucket + htable->nbucket;
	while (y<htable->nchain && y!=STN_UNDEF) {// y<htable->nchain - можно не проверять
		if (_strcmp(dynstr  + dynsym[y].st_name, name)==0) 
			return dynsym[y].st_value;
		else printf(" `%s`", dynstr  + dynsym[y].st_name);
		y = chain[y];
	}
	return 0;
}
static Elf64_Addr elf64_hashtable_lookup(const ElfHash_t *htable, const char *name, Elf64_Sym* dynsym, const char* dynstr)
{
	uint32_t key = elf_hash(name);
	uint32_t y = htable->bucket[key % htable->nbucket];// первая таблица по хешам
	const uint32_t *chain = htable->bucket + htable->nbucket;
	while (y<htable->nchain && y!=STN_UNDEF) {// y<htable->nchain - можно не проверять
		if (_strcmp(dynstr  + dynsym[y].st_name, name)==0) 
			return dynsym[y].st_value;
		else printf(" `%s`", dynstr  + dynsym[y].st_name);
		y = chain[y];
	}
	return 0;
}
typedef struct _GnuHash GnuHash_t;
struct _GnuHash {
	uint32_t nbuckets;
	uint32_t sym_bias;		// индекс первого символа, участвующего в хеше
	uint32_t bloom_size;    // размер bloom-фильтра (в словах)
	uint32_t bloom_shift;   // сдвиг для второго бита bloom
	Elf32_Addr bloom[0];
};
static Elf32_Addr elf32_gnu_htable_lookup(const GnuHash_t *htable, const char *name, Elf32_Sym* dynsym, const char* dynstr)
{
	uint32_t key = elf_gnu_hash(name);
	const uint32_t *bucket = htable->bloom + htable->bloom_size;
	const uint32_t *chain_zero = bucket + htable->nbuckets - htable->sym_bias;
	uint32_t y = bucket[key % htable->nbuckets];
	if (y < htable->sym_bias) {
		printf (" y=%d < bias=%d, nbuckets=%d, bloom_sz=%d\n", y, htable->sym_bias, htable->nbuckets, htable->bloom_size);
		return 0;
	}
	const uint32_t *chain = chain_zero + y;
	do {
		if (((*chain ^ key) >> 1) == 0) {
			y = chain - chain_zero;//ELF_MACHINE_HASH_SYMIDX (map, chain);
			printf (" y=%d,", y);
			if (_strcmp(dynstr + dynsym[y].st_name, name)==0) 
				return dynsym[y].st_value;
		}
		printf (".%x=%x\n", *chain,key);
	} while ((*chain++ & 1u) == 0);
	return 0;
}

#if 1//def TEST_ELF
#include <inttypes.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "r3_args.h"
struct _E_indent {
	uint32_t magic;	// 0x7f 0x45 0x4c 0x46
	uint8_t class;	// 1- 32 bit, 2- 64 bit
	uint8_t data;	// 1- little endian, 2- big endian
	uint8_t version;// 1- current
	uint8_t os_abi;
	uint8_t abi_version;
	uint8_t pad[7];
};


typedef struct _Names Names_t;
struct _Names {
	uint32_t key; 
	const char* name;
};

static const Names_t pt_names[] = {
	{PT_NULL, 		"NULL"},
	{PT_LOAD, 		"LOAD"},
	{PT_DYNAMIC, 	"DYNAMIC"},
	{PT_INTERP, 	"INTERP"},
	{PT_NOTE, 		"NOTE"},
	{PT_SHLIB, 		"SHLIB"},
	{PT_PHDR, 		"PHDR"},// PT_SHDR
	{PT_TLS, 		"TLS"},	/* Thread local storage segment */
	{PT_GNU_EH_FRAME,"EH_FRAME"},
	{PT_GNU_STACK,	"GNU_STACK"},
	{PT_GNU_RELRO,	"GNU_RELRO"},
	{PT_GNU_PROPERTY,"PROPERTY"},
	{PT_GNU_SFRAME, "SFRAME"},
	{PT_ARM_ARCHEXT,"ARCHEXT"},
	{PT_ARM_EXIDX, 	"ARM_EXIDX"}
};

/*!
HOWTO()
The following nomenclature is used for the operation:
• S (when used on its own) is the address of the symbol.
• A is the addend for the relocation.
• P is the address of the place being relocated (derived from r_offset).
• Pa is the adjusted address of the place being relocated, defined as (P & 0xFFFFFFFC).
• T is 1 if the target symbol S has type STT_FUNC and the symbol addresses a Thumb instruction; it is 0 otherwise.
• B(S) is the addressing origin of the output segment defining the symbol S. The origin is not required to be the base address of the segment. This value must always be word-aligned.
• GOT_ORG is the addressing origin of the Global Offset Table (the indirection table for imported data addresses). This value must always be word-aligned. See Proxy generating relocations (page 40).
• GOT(S) is the address of the GOT entry for the symbol S.
*/
static const Names_t rel_type_names[] = {
	{ 0, 	"R_ARM_NONE"},
	{ 2, 	"R_ARM_ABS32"}, 	// Data:  (S + A) | T
	{ 3,	"R_ARM_REL32"},		// Data: ((S + A) | T) | -P
	{ 5, 	"R_ARM_ABS16"},		// 
	{10, 	"R_ARM_THM_CALL"},  // Thumb32: ((S + A) | T) - P :=X & 0x01FFFFFE \sa R_ARM_THM_PC22
// Dynamic relocations
	{20,	"R_ARM_GLOB_COPY"},	// Misc
	{21,	"R_ARM_GLOB_DAT"},  // Data:  (S + A) | T
	{22, 	"R_ARM_JUMP_SLOT"}, // Data:  (S + A) | T
	{23, 	"R_ARM_RELATIVE"},  // Data: B(S)+ A
	{25, 	"R_ARM_BASE_PREL"},	// Data: B(S)+ A – P
	{26, 	"R_ARM_GOT_BREL"},	// Data: GOT(S) + A – GOT_ORG
	{30, 	"R_ARM_THM_JUMP24"},// Thumb32: ((S + A) | T) - P :=X & 0x01FFFFFE
	{38,	"R_ARM_TARGET1"}, 	// Misc
	{42, 	"R_ARM_PREL31"},	// Data, 
	{47,	"R_ARM_THM_MOVW_ABS_NC"},// Thumb32:(S + A) | T	:lower16  X & 0x0000FFFF
	{48,	"R_ARM_THM_MOVT_ABS"}, 	 // Thumb32: S + A		:upper16  X & 0xFFFF0000
	{49,	"R_ARM_THM_MOVW_PREL_NC"},	// Thumb32:((S + A) | T) - P	:lower16 
	{50,	"R_ARM_THM_MOVT_PREL"},		// Thumb32:  (S + A) - P		:upper16
	{51, 	"R_ARM_THM_JUMP19"},	 // ((S + A) | T) - P
//	{93, 	"R_ARM_THM_TLS_CALL"},
//	{102, 	"R_ARM_THM_JUMP11"},	 // Thumb16: S + A - P
//	{103, 	"R_ARM_THM_JUMP8"},	 	 // Thumb16: S + A - P
//  Armv8.1-M Mainline Branch Future relocations:
	{136, 	"R_ARM_THM_BF16"},	// ((S + A) | T) - P :=X & 0x0001FFFE
	{137, 	"R_ARM_THM_BF12"},	// ((S + A) | T) - P :=X & 0x00001FFE
	{138, 	"R_ARM_THM_BF18"},	// ((S + A) | T) - P :=X & 0x0007FFFE

};
#define ELF_RELOC(n, d) {d, #n},
#define NAMES_SIZE(n)  sizeof(n)/sizeof(Names_t)
#define USED(x) ((void)(x))
static const Names_t rela_type_names_i386   [] = {
ELF_RELOC(R_386_NONE,           0)
ELF_RELOC(R_386_32,             1)
ELF_RELOC(R_386_PC32,           2)
ELF_RELOC(R_386_GOT32,          3)
ELF_RELOC(R_386_PLT32,          4)
ELF_RELOC(R_386_COPY,           5)
ELF_RELOC(R_386_GLOB_DAT,       6)
ELF_RELOC(R_386_JUMP_SLOT,      7)
ELF_RELOC(R_386_RELATIVE,       8)
ELF_RELOC(R_386_GOTOFF,         9)
ELF_RELOC(R_386_GOTPC,          10)
ELF_RELOC(R_386_32PLT,          11)
ELF_RELOC(R_386_TLS_TPOFF,      14)
ELF_RELOC(R_386_TLS_IE,         15)
ELF_RELOC(R_386_TLS_GOTIE,      16)
ELF_RELOC(R_386_TLS_LE,         17)
ELF_RELOC(R_386_TLS_GD,         18)
ELF_RELOC(R_386_TLS_LDM,        19)
ELF_RELOC(R_386_16,             20)
ELF_RELOC(R_386_PC16,           21)
ELF_RELOC(R_386_8,              22)
ELF_RELOC(R_386_PC8,            23)
ELF_RELOC(R_386_TLS_GD_32,      24)
ELF_RELOC(R_386_TLS_GD_PUSH,    25)
ELF_RELOC(R_386_TLS_GD_CALL,    26)
ELF_RELOC(R_386_TLS_GD_POP,     27)
ELF_RELOC(R_386_TLS_LDM_32,     28)
ELF_RELOC(R_386_TLS_LDM_PUSH,   29)
ELF_RELOC(R_386_TLS_LDM_CALL,   30)
ELF_RELOC(R_386_TLS_LDM_POP,    31)
ELF_RELOC(R_386_TLS_LDO_32,     32)
ELF_RELOC(R_386_TLS_IE_32,      33)
ELF_RELOC(R_386_TLS_LE_32,      34)
ELF_RELOC(R_386_TLS_DTPMOD32,   35)
ELF_RELOC(R_386_TLS_DTPOFF32,   36)
ELF_RELOC(R_386_TLS_TPOFF32,    37)
ELF_RELOC(R_386_TLS_GOTDESC,    39)
ELF_RELOC(R_386_TLS_DESC_CALL,  40)
ELF_RELOC(R_386_TLS_DESC,       41)
ELF_RELOC(R_386_IRELATIVE,      42)
ELF_RELOC(R_386_GOT32X,         43)
};
static const Names_t rela_type_names_arm    [] = {
ELF_RELOC(R_ARM_NONE,                   0x00)
ELF_RELOC(R_ARM_PC24,                   0x01)
ELF_RELOC(R_ARM_ABS32,                  0x02)
ELF_RELOC(R_ARM_REL32,                  0x03)
ELF_RELOC(R_ARM_LDR_PC_G0,              0x04)
ELF_RELOC(R_ARM_ABS16,                  0x05)
ELF_RELOC(R_ARM_ABS12,                  0x06)
ELF_RELOC(R_ARM_THM_ABS5,               0x07)
ELF_RELOC(R_ARM_ABS8,                   0x08)
ELF_RELOC(R_ARM_SBREL32,                0x09)
ELF_RELOC(R_ARM_THM_CALL,               0x0a)
ELF_RELOC(R_ARM_THM_PC8,                0x0b)
ELF_RELOC(R_ARM_BREL_ADJ,               0x0c)
ELF_RELOC(R_ARM_TLS_DESC,               0x0d)
ELF_RELOC(R_ARM_THM_SWI8,               0x0e)
ELF_RELOC(R_ARM_XPC25,                  0x0f)
ELF_RELOC(R_ARM_THM_XPC22,              0x10)
ELF_RELOC(R_ARM_TLS_DTPMOD32,           0x11)
ELF_RELOC(R_ARM_TLS_DTPOFF32,           0x12)
ELF_RELOC(R_ARM_TLS_TPOFF32,            0x13)
ELF_RELOC(R_ARM_COPY,                   0x14)
ELF_RELOC(R_ARM_GLOB_DAT,               0x15)
ELF_RELOC(R_ARM_JUMP_SLOT,              0x16)
ELF_RELOC(R_ARM_RELATIVE,               0x17)
ELF_RELOC(R_ARM_GOTOFF32,               0x18)
ELF_RELOC(R_ARM_BASE_PREL,              0x19)
ELF_RELOC(R_ARM_GOT_BREL,               0x1a)
ELF_RELOC(R_ARM_PLT32,                  0x1b)
ELF_RELOC(R_ARM_CALL,                   0x1c)
ELF_RELOC(R_ARM_JUMP24,                 0x1d)
ELF_RELOC(R_ARM_THM_JUMP24,             0x1e)
ELF_RELOC(R_ARM_BASE_ABS,               0x1f)
ELF_RELOC(R_ARM_ALU_PCREL_7_0,          0x20)
ELF_RELOC(R_ARM_ALU_PCREL_15_8,         0x21)
ELF_RELOC(R_ARM_ALU_PCREL_23_15,        0x22)
ELF_RELOC(R_ARM_LDR_SBREL_11_0_NC,      0x23)
ELF_RELOC(R_ARM_ALU_SBREL_19_12_NC,     0x24)
ELF_RELOC(R_ARM_ALU_SBREL_27_20_CK,     0x25)
ELF_RELOC(R_ARM_TARGET1,                0x26)
ELF_RELOC(R_ARM_SBREL31,                0x27)
ELF_RELOC(R_ARM_V4BX,                   0x28)
ELF_RELOC(R_ARM_TARGET2,                0x29)
ELF_RELOC(R_ARM_PREL31,                 0x2a)
ELF_RELOC(R_ARM_MOVW_ABS_NC,            0x2b)
ELF_RELOC(R_ARM_MOVT_ABS,               0x2c)
ELF_RELOC(R_ARM_MOVW_PREL_NC,           0x2d)
ELF_RELOC(R_ARM_MOVT_PREL,              0x2e)
ELF_RELOC(R_ARM_THM_MOVW_ABS_NC,        0x2f)
ELF_RELOC(R_ARM_THM_MOVT_ABS,           0x30)
ELF_RELOC(R_ARM_THM_MOVW_PREL_NC,       0x31)
ELF_RELOC(R_ARM_THM_MOVT_PREL,          0x32)
ELF_RELOC(R_ARM_THM_JUMP19,             0x33)
ELF_RELOC(R_ARM_THM_JUMP6,              0x34)
ELF_RELOC(R_ARM_THM_ALU_PREL_11_0,      0x35)
ELF_RELOC(R_ARM_THM_PC12,               0x36)
ELF_RELOC(R_ARM_ABS32_NOI,              0x37)
ELF_RELOC(R_ARM_REL32_NOI,              0x38)
ELF_RELOC(R_ARM_ALU_PC_G0_NC,           0x39)
ELF_RELOC(R_ARM_ALU_PC_G0,              0x3a)
ELF_RELOC(R_ARM_ALU_PC_G1_NC,           0x3b)
ELF_RELOC(R_ARM_ALU_PC_G1,              0x3c)
ELF_RELOC(R_ARM_ALU_PC_G2,              0x3d)
ELF_RELOC(R_ARM_LDR_PC_G1,              0x3e)
ELF_RELOC(R_ARM_LDR_PC_G2,              0x3f)
ELF_RELOC(R_ARM_LDRS_PC_G0,             0x40)
ELF_RELOC(R_ARM_LDRS_PC_G1,             0x41)
ELF_RELOC(R_ARM_LDRS_PC_G2,             0x42)
ELF_RELOC(R_ARM_LDC_PC_G0,              0x43)
ELF_RELOC(R_ARM_LDC_PC_G1,              0x44)
ELF_RELOC(R_ARM_LDC_PC_G2,              0x45)
ELF_RELOC(R_ARM_ALU_SB_G0_NC,           0x46)
ELF_RELOC(R_ARM_ALU_SB_G0,              0x47)
ELF_RELOC(R_ARM_ALU_SB_G1_NC,           0x48)
ELF_RELOC(R_ARM_ALU_SB_G1,              0x49)
ELF_RELOC(R_ARM_ALU_SB_G2,              0x4a)
ELF_RELOC(R_ARM_LDR_SB_G0,              0x4b)
ELF_RELOC(R_ARM_LDR_SB_G1,              0x4c)
ELF_RELOC(R_ARM_LDR_SB_G2,              0x4d)
ELF_RELOC(R_ARM_LDRS_SB_G0,             0x4e)
ELF_RELOC(R_ARM_LDRS_SB_G1,             0x4f)
ELF_RELOC(R_ARM_LDRS_SB_G2,             0x50)
ELF_RELOC(R_ARM_LDC_SB_G0,              0x51)
ELF_RELOC(R_ARM_LDC_SB_G1,              0x52)
ELF_RELOC(R_ARM_LDC_SB_G2,              0x53)
ELF_RELOC(R_ARM_MOVW_BREL_NC,           0x54)
ELF_RELOC(R_ARM_MOVT_BREL,              0x55)
ELF_RELOC(R_ARM_MOVW_BREL,              0x56)
ELF_RELOC(R_ARM_THM_MOVW_BREL_NC,       0x57)
ELF_RELOC(R_ARM_THM_MOVT_BREL,          0x58)
ELF_RELOC(R_ARM_THM_MOVW_BREL,          0x59)
ELF_RELOC(R_ARM_TLS_GOTDESC,            0x5a)
ELF_RELOC(R_ARM_TLS_CALL,               0x5b)
ELF_RELOC(R_ARM_TLS_DESCSEQ,            0x5c)
ELF_RELOC(R_ARM_THM_TLS_CALL,           0x5d)
ELF_RELOC(R_ARM_PLT32_ABS,              0x5e)
ELF_RELOC(R_ARM_GOT_ABS,                0x5f)
ELF_RELOC(R_ARM_GOT_PREL,               0x60)
ELF_RELOC(R_ARM_GOT_BREL12,             0x61)
ELF_RELOC(R_ARM_GOTOFF12,               0x62)
ELF_RELOC(R_ARM_GOTRELAX,               0x63)
ELF_RELOC(R_ARM_GNU_VTENTRY,            0x64)
ELF_RELOC(R_ARM_GNU_VTINHERIT,          0x65)
ELF_RELOC(R_ARM_THM_JUMP11,             0x66)
ELF_RELOC(R_ARM_THM_JUMP8,              0x67)
ELF_RELOC(R_ARM_TLS_GD32,               0x68)
ELF_RELOC(R_ARM_TLS_LDM32,              0x69)
ELF_RELOC(R_ARM_TLS_LDO32,              0x6a)
ELF_RELOC(R_ARM_TLS_IE32,               0x6b)
ELF_RELOC(R_ARM_TLS_LE32,               0x6c)
ELF_RELOC(R_ARM_TLS_LDO12,              0x6d)
ELF_RELOC(R_ARM_TLS_LE12,               0x6e)
ELF_RELOC(R_ARM_TLS_IE12GP,             0x6f)
ELF_RELOC(R_ARM_PRIVATE_0,              0x70)
ELF_RELOC(R_ARM_PRIVATE_1,              0x71)
ELF_RELOC(R_ARM_PRIVATE_2,              0x72)
ELF_RELOC(R_ARM_PRIVATE_3,              0x73)
ELF_RELOC(R_ARM_PRIVATE_4,              0x74)
ELF_RELOC(R_ARM_PRIVATE_5,              0x75)
ELF_RELOC(R_ARM_PRIVATE_6,              0x76)
ELF_RELOC(R_ARM_PRIVATE_7,              0x77)
ELF_RELOC(R_ARM_PRIVATE_8,              0x78)
ELF_RELOC(R_ARM_PRIVATE_9,              0x79)
ELF_RELOC(R_ARM_PRIVATE_10,             0x7a)
ELF_RELOC(R_ARM_PRIVATE_11,             0x7b)
ELF_RELOC(R_ARM_PRIVATE_12,             0x7c)
ELF_RELOC(R_ARM_PRIVATE_13,             0x7d)
ELF_RELOC(R_ARM_PRIVATE_14,             0x7e)
ELF_RELOC(R_ARM_PRIVATE_15,             0x7f)
ELF_RELOC(R_ARM_ME_TOO,                 0x80)
ELF_RELOC(R_ARM_THM_TLS_DESCSEQ16,      0x81)
ELF_RELOC(R_ARM_THM_TLS_DESCSEQ32,      0x82)
ELF_RELOC(R_ARM_THM_ALU_ABS_G0_NC,      0x84)
ELF_RELOC(R_ARM_THM_ALU_ABS_G1_NC,      0x85)
ELF_RELOC(R_ARM_THM_ALU_ABS_G2_NC,      0x86)
ELF_RELOC(R_ARM_THM_ALU_ABS_G3,         0x87)
ELF_RELOC(R_ARM_THM_BF16,               0x88)
ELF_RELOC(R_ARM_THM_BF12,               0x89)
ELF_RELOC(R_ARM_THM_BF18,               0x8a)
ELF_RELOC(R_ARM_IRELATIVE,              0xa0)
ELF_RELOC(R_ARM_GOTFUNCDESC,            0xa1)
ELF_RELOC(R_ARM_GOTOFFFUNCDESC,         0xa2)
ELF_RELOC(R_ARM_FUNCDESC,               0xa3)
ELF_RELOC(R_ARM_FUNCDESC_VALUE,         0xa4)
ELF_RELOC(R_ARM_TLS_GD32_FDPIC,         0xa5)
ELF_RELOC(R_ARM_TLS_LDM32_FDPIC,        0xa6)
ELF_RELOC(R_ARM_TLS_IE32_FDPIC,         0xa7)
};
static const Names_t rela_type_names_riscv  [] = {
ELF_RELOC(R_RISCV_NONE,               0)
ELF_RELOC(R_RISCV_32,                 1)
ELF_RELOC(R_RISCV_64,                 2)
ELF_RELOC(R_RISCV_RELATIVE,           3)
ELF_RELOC(R_RISCV_COPY,               4)
ELF_RELOC(R_RISCV_JUMP_SLOT,          5)
ELF_RELOC(R_RISCV_TLS_DTPMOD32,       6)
ELF_RELOC(R_RISCV_TLS_DTPMOD64,       7)
ELF_RELOC(R_RISCV_TLS_DTPREL32,       8)
ELF_RELOC(R_RISCV_TLS_DTPREL64,       9)
ELF_RELOC(R_RISCV_TLS_TPREL32,       10)
ELF_RELOC(R_RISCV_TLS_TPREL64,       11)
ELF_RELOC(R_RISCV_TLSDESC,           12)
ELF_RELOC(R_RISCV_BRANCH,            16)
ELF_RELOC(R_RISCV_JAL,               17)
ELF_RELOC(R_RISCV_CALL,              18)
ELF_RELOC(R_RISCV_CALL_PLT,          19)
ELF_RELOC(R_RISCV_GOT_HI20,          20)
ELF_RELOC(R_RISCV_TLS_GOT_HI20,      21)
ELF_RELOC(R_RISCV_TLS_GD_HI20,       22)
ELF_RELOC(R_RISCV_PCREL_HI20,        23)
ELF_RELOC(R_RISCV_PCREL_LO12_I,      24)
ELF_RELOC(R_RISCV_PCREL_LO12_S,      25)
ELF_RELOC(R_RISCV_HI20,              26)
ELF_RELOC(R_RISCV_LO12_I,            27)
ELF_RELOC(R_RISCV_LO12_S,            28)
ELF_RELOC(R_RISCV_TPREL_HI20,        29)
ELF_RELOC(R_RISCV_TPREL_LO12_I,      30)
ELF_RELOC(R_RISCV_TPREL_LO12_S,      31)
ELF_RELOC(R_RISCV_TPREL_ADD,         32)
ELF_RELOC(R_RISCV_ADD8,              33)
ELF_RELOC(R_RISCV_ADD16,             34)
ELF_RELOC(R_RISCV_ADD32,             35)
ELF_RELOC(R_RISCV_ADD64,             36)
ELF_RELOC(R_RISCV_SUB8,              37)
ELF_RELOC(R_RISCV_SUB16,             38)
ELF_RELOC(R_RISCV_SUB32,             39)
ELF_RELOC(R_RISCV_SUB64,             40)
ELF_RELOC(R_RISCV_GOT32_PCREL,       41)
ELF_RELOC(R_RISCV_ALIGN,             43)
ELF_RELOC(R_RISCV_RVC_BRANCH,        44)
ELF_RELOC(R_RISCV_RVC_JUMP,          45)
ELF_RELOC(R_RISCV_RELAX,             51)
ELF_RELOC(R_RISCV_SUB6,              52)
ELF_RELOC(R_RISCV_SET6,              53)
ELF_RELOC(R_RISCV_SET8,              54)
ELF_RELOC(R_RISCV_SET16,             55)
ELF_RELOC(R_RISCV_SET32,             56)
ELF_RELOC(R_RISCV_32_PCREL,          57)
ELF_RELOC(R_RISCV_IRELATIVE,         58)
ELF_RELOC(R_RISCV_PLT32,             59)
ELF_RELOC(R_RISCV_SET_ULEB128,       60)
ELF_RELOC(R_RISCV_SUB_ULEB128,       61)
ELF_RELOC(R_RISCV_TLSDESC_HI20,      62)
ELF_RELOC(R_RISCV_TLSDESC_LOAD_LO12, 63)
ELF_RELOC(R_RISCV_TLSDESC_ADD_LO12,  64)
ELF_RELOC(R_RISCV_TLSDESC_CALL,      65)
};
static const Names_t rela_type_names_x86_64 [] = {
ELF_RELOC(R_X86_64_NONE,        0)
ELF_RELOC(R_X86_64_64,          1)
ELF_RELOC(R_X86_64_PC32,        2)
ELF_RELOC(R_X86_64_GOT32,       3)
ELF_RELOC(R_X86_64_PLT32,       4)
ELF_RELOC(R_X86_64_COPY,        5)
ELF_RELOC(R_X86_64_GLOB_DAT,    6)
ELF_RELOC(R_X86_64_JUMP_SLOT,   7)
ELF_RELOC(R_X86_64_RELATIVE,    8)
ELF_RELOC(R_X86_64_GOTPCREL,    9)
ELF_RELOC(R_X86_64_32,          10)
ELF_RELOC(R_X86_64_32S,         11)
ELF_RELOC(R_X86_64_16,          12)
ELF_RELOC(R_X86_64_PC16,        13)
ELF_RELOC(R_X86_64_8,           14)
ELF_RELOC(R_X86_64_PC8,         15)
ELF_RELOC(R_X86_64_DTPMOD64,    16)
ELF_RELOC(R_X86_64_DTPOFF64,    17)
ELF_RELOC(R_X86_64_TPOFF64,     18)
ELF_RELOC(R_X86_64_TLSGD,       19)
ELF_RELOC(R_X86_64_TLSLD,       20)
ELF_RELOC(R_X86_64_DTPOFF32,    21)
ELF_RELOC(R_X86_64_GOTTPOFF,    22)
ELF_RELOC(R_X86_64_TPOFF32,     23)
ELF_RELOC(R_X86_64_PC64,        24)
ELF_RELOC(R_X86_64_GOTOFF64,    25)
ELF_RELOC(R_X86_64_GOTPC32,     26)
ELF_RELOC(R_X86_64_GOT64,       27)
ELF_RELOC(R_X86_64_GOTPCREL64,  28)
ELF_RELOC(R_X86_64_GOTPC64,     29)
ELF_RELOC(R_X86_64_GOTPLT64,    30)
ELF_RELOC(R_X86_64_PLTOFF64,    31)
ELF_RELOC(R_X86_64_SIZE32,      32)
ELF_RELOC(R_X86_64_SIZE64,      33)
ELF_RELOC(R_X86_64_GOTPC32_TLSDESC,  34)
ELF_RELOC(R_X86_64_TLSDESC_CALL,     35)
ELF_RELOC(R_X86_64_TLSDESC,     36)
ELF_RELOC(R_X86_64_IRELATIVE,   37)
ELF_RELOC(R_X86_64_GOTPCRELX,   41)
ELF_RELOC(R_X86_64_REX_GOTPCRELX,    42)
ELF_RELOC(R_X86_64_CODE_4_GOTPCRELX,    43)
ELF_RELOC(R_X86_64_CODE_4_GOTTPOFF,    44)
ELF_RELOC(R_X86_64_CODE_4_GOTPC32_TLSDESC,    45)
ELF_RELOC(R_X86_64_CODE_6_GOTTPOFF,    50)
};
static const Names_t rela_type_names_aarch64[] = {
ELF_RELOC(R_AARCH64_NONE,                                0)
// Data relocations
ELF_RELOC(R_AARCH64_ABS64,                           0x101)
ELF_RELOC(R_AARCH64_ABS32,                           0x102)
ELF_RELOC(R_AARCH64_ABS16,                           0x103)
ELF_RELOC(R_AARCH64_PREL64,                          0x104)
ELF_RELOC(R_AARCH64_PREL32,                          0x105)
ELF_RELOC(R_AARCH64_PREL16,                          0x106)
// Static AArch64 relocations
ELF_RELOC(R_AARCH64_MOVW_UABS_G0,                    0x107)
ELF_RELOC(R_AARCH64_MOVW_UABS_G0_NC,                 0x108)
ELF_RELOC(R_AARCH64_MOVW_UABS_G1,                    0x109)
ELF_RELOC(R_AARCH64_MOVW_UABS_G1_NC,                 0x10a)
ELF_RELOC(R_AARCH64_MOVW_UABS_G2,                    0x10b)
ELF_RELOC(R_AARCH64_MOVW_UABS_G2_NC,                 0x10c)
ELF_RELOC(R_AARCH64_MOVW_UABS_G3,                    0x10d)
ELF_RELOC(R_AARCH64_MOVW_SABS_G0,                    0x10e)
ELF_RELOC(R_AARCH64_MOVW_SABS_G1,                    0x10f)
ELF_RELOC(R_AARCH64_MOVW_SABS_G2,                    0x110)
ELF_RELOC(R_AARCH64_LD_PREL_LO19,                    0x111)
ELF_RELOC(R_AARCH64_ADR_PREL_LO21,                   0x112)
ELF_RELOC(R_AARCH64_ADR_PREL_PG_HI21,                0x113)
ELF_RELOC(R_AARCH64_ADR_PREL_PG_HI21_NC,             0x114)
ELF_RELOC(R_AARCH64_ADD_ABS_LO12_NC,                 0x115)
ELF_RELOC(R_AARCH64_LDST8_ABS_LO12_NC,               0x116)
ELF_RELOC(R_AARCH64_TSTBR14,                         0x117)
ELF_RELOC(R_AARCH64_CONDBR19,                        0x118)
ELF_RELOC(R_AARCH64_JUMP26,                          0x11a)
ELF_RELOC(R_AARCH64_CALL26,                          0x11b)
ELF_RELOC(R_AARCH64_LDST16_ABS_LO12_NC,              0x11c)
ELF_RELOC(R_AARCH64_LDST32_ABS_LO12_NC,              0x11d)
ELF_RELOC(R_AARCH64_LDST64_ABS_LO12_NC,              0x11e)
ELF_RELOC(R_AARCH64_MOVW_PREL_G0,                    0x11f)
ELF_RELOC(R_AARCH64_MOVW_PREL_G0_NC,                 0x120)
ELF_RELOC(R_AARCH64_MOVW_PREL_G1,                    0x121)
ELF_RELOC(R_AARCH64_MOVW_PREL_G1_NC,                 0x122)
ELF_RELOC(R_AARCH64_MOVW_PREL_G2,                    0x123)
ELF_RELOC(R_AARCH64_MOVW_PREL_G2_NC,                 0x124)
ELF_RELOC(R_AARCH64_MOVW_PREL_G3,                    0x125)
ELF_RELOC(R_AARCH64_LDST128_ABS_LO12_NC,             0x12b)
ELF_RELOC(R_AARCH64_MOVW_GOTOFF_G0,                  0x12c)
ELF_RELOC(R_AARCH64_MOVW_GOTOFF_G0_NC,               0x12d)
ELF_RELOC(R_AARCH64_MOVW_GOTOFF_G1,                  0x12e)
ELF_RELOC(R_AARCH64_MOVW_GOTOFF_G1_NC,               0x12f)
ELF_RELOC(R_AARCH64_MOVW_GOTOFF_G2,                  0x130)
ELF_RELOC(R_AARCH64_MOVW_GOTOFF_G2_NC,               0x131)
ELF_RELOC(R_AARCH64_MOVW_GOTOFF_G3,                  0x132)
ELF_RELOC(R_AARCH64_GOTREL64,                        0x133)
ELF_RELOC(R_AARCH64_GOTREL32,                        0x134)
ELF_RELOC(R_AARCH64_GOT_LD_PREL19,                   0x135)
ELF_RELOC(R_AARCH64_LD64_GOTOFF_LO15,                0x136)
ELF_RELOC(R_AARCH64_ADR_GOT_PAGE,                    0x137)
ELF_RELOC(R_AARCH64_LD64_GOT_LO12_NC,                0x138)
ELF_RELOC(R_AARCH64_LD64_GOTPAGE_LO15,               0x139)
ELF_RELOC(R_AARCH64_PLT32,                           0x13a)
ELF_RELOC(R_AARCH64_GOTPCREL32,                      0x13b)
ELF_RELOC(R_AARCH64_PATCHINST,                       0x13c)
ELF_RELOC(R_AARCH64_FUNCINIT64,                      0x13d)
// General dynamic TLS relocations
ELF_RELOC(R_AARCH64_TLSGD_ADR_PREL21,                0x200)
ELF_RELOC(R_AARCH64_TLSGD_ADR_PAGE21,                0x201)
ELF_RELOC(R_AARCH64_TLSGD_ADD_LO12_NC,               0x202)
ELF_RELOC(R_AARCH64_TLSGD_MOVW_G1,                   0x203)
ELF_RELOC(R_AARCH64_TLSGD_MOVW_G0_NC,                0x204)
// Local dynamic TLS relocations
ELF_RELOC(R_AARCH64_TLSLD_ADR_PREL21,                0x205)
ELF_RELOC(R_AARCH64_TLSLD_ADR_PAGE21,                0x206)
ELF_RELOC(R_AARCH64_TLSLD_ADD_LO12_NC,               0x207)
ELF_RELOC(R_AARCH64_TLSLD_MOVW_G1,                   0x208)
ELF_RELOC(R_AARCH64_TLSLD_MOVW_G0_NC,                0x209)
ELF_RELOC(R_AARCH64_TLSLD_LD_PREL19,                 0x20a)
ELF_RELOC(R_AARCH64_TLSLD_MOVW_DTPREL_G2,            0x20b)
ELF_RELOC(R_AARCH64_TLSLD_MOVW_DTPREL_G1,            0x20c)
ELF_RELOC(R_AARCH64_TLSLD_MOVW_DTPREL_G1_NC,         0x20d)
ELF_RELOC(R_AARCH64_TLSLD_MOVW_DTPREL_G0,            0x20e)
ELF_RELOC(R_AARCH64_TLSLD_MOVW_DTPREL_G0_NC,         0x20f)
ELF_RELOC(R_AARCH64_TLSLD_ADD_DTPREL_HI12,           0x210)
ELF_RELOC(R_AARCH64_TLSLD_ADD_DTPREL_LO12,           0x211)
ELF_RELOC(R_AARCH64_TLSLD_ADD_DTPREL_LO12_NC,        0x212)
ELF_RELOC(R_AARCH64_TLSLD_LDST8_DTPREL_LO12,         0x213)
ELF_RELOC(R_AARCH64_TLSLD_LDST8_DTPREL_LO12_NC,      0x214)
ELF_RELOC(R_AARCH64_TLSLD_LDST16_DTPREL_LO12,        0x215)
ELF_RELOC(R_AARCH64_TLSLD_LDST16_DTPREL_LO12_NC,     0x216)
ELF_RELOC(R_AARCH64_TLSLD_LDST32_DTPREL_LO12,        0x217)
ELF_RELOC(R_AARCH64_TLSLD_LDST32_DTPREL_LO12_NC,     0x218)
ELF_RELOC(R_AARCH64_TLSLD_LDST64_DTPREL_LO12,        0x219)
ELF_RELOC(R_AARCH64_TLSLD_LDST64_DTPREL_LO12_NC,     0x21a)
ELF_RELOC(R_AARCH64_TLSIE_MOVW_GOTTPREL_G1,          0x21b)
ELF_RELOC(R_AARCH64_TLSIE_MOVW_GOTTPREL_G0_NC,       0x21c)
ELF_RELOC(R_AARCH64_TLSIE_ADR_GOTTPREL_PAGE21,       0x21d)
ELF_RELOC(R_AARCH64_TLSIE_LD64_GOTTPREL_LO12_NC,     0x21e)
ELF_RELOC(R_AARCH64_TLSIE_LD_GOTTPREL_PREL19,        0x21f)
// Local exec TLS relocations
ELF_RELOC(R_AARCH64_TLSLE_MOVW_TPREL_G2,             0x220)
ELF_RELOC(R_AARCH64_TLSLE_MOVW_TPREL_G1,             0x221)
ELF_RELOC(R_AARCH64_TLSLE_MOVW_TPREL_G1_NC,          0x222)
ELF_RELOC(R_AARCH64_TLSLE_MOVW_TPREL_G0,             0x223)
ELF_RELOC(R_AARCH64_TLSLE_MOVW_TPREL_G0_NC,          0x224)
ELF_RELOC(R_AARCH64_TLSLE_ADD_TPREL_HI12,            0x225)
ELF_RELOC(R_AARCH64_TLSLE_ADD_TPREL_LO12,            0x226)
ELF_RELOC(R_AARCH64_TLSLE_ADD_TPREL_LO12_NC,         0x227)
ELF_RELOC(R_AARCH64_TLSLE_LDST8_TPREL_LO12,          0x228)
ELF_RELOC(R_AARCH64_TLSLE_LDST8_TPREL_LO12_NC,       0x229)
ELF_RELOC(R_AARCH64_TLSLE_LDST16_TPREL_LO12,         0x22a)
ELF_RELOC(R_AARCH64_TLSLE_LDST16_TPREL_LO12_NC,      0x22b)
ELF_RELOC(R_AARCH64_TLSLE_LDST32_TPREL_LO12,         0x22c)
ELF_RELOC(R_AARCH64_TLSLE_LDST32_TPREL_LO12_NC,      0x22d)
ELF_RELOC(R_AARCH64_TLSLE_LDST64_TPREL_LO12,         0x22e)
ELF_RELOC(R_AARCH64_TLSLE_LDST64_TPREL_LO12_NC,      0x22f)
// TLS descriptor relocations
ELF_RELOC(R_AARCH64_TLSDESC_LD_PREL19,               0x230)
ELF_RELOC(R_AARCH64_TLSDESC_ADR_PREL21,              0x231)
ELF_RELOC(R_AARCH64_TLSDESC_ADR_PAGE21,              0x232)
ELF_RELOC(R_AARCH64_TLSDESC_LD64_LO12,               0x233)
ELF_RELOC(R_AARCH64_TLSDESC_ADD_LO12,                0x234)
ELF_RELOC(R_AARCH64_TLSDESC_OFF_G1,                  0x235)
ELF_RELOC(R_AARCH64_TLSDESC_OFF_G0_NC,               0x236)
ELF_RELOC(R_AARCH64_TLSDESC_LDR,                     0x237)
ELF_RELOC(R_AARCH64_TLSDESC_ADD,                     0x238)
ELF_RELOC(R_AARCH64_TLSDESC_CALL,                    0x239)
ELF_RELOC(R_AARCH64_TLSLE_LDST128_TPREL_LO12,        0x23a)
ELF_RELOC(R_AARCH64_TLSLE_LDST128_TPREL_LO12_NC,     0x23b)
ELF_RELOC(R_AARCH64_TLSLD_LDST128_DTPREL_LO12,       0x23c)
ELF_RELOC(R_AARCH64_TLSLD_LDST128_DTPREL_LO12_NC,    0x23d)

ELF_RELOC(R_AARCH64_AUTH_ABS64,                      0x244)
ELF_RELOC(R_AARCH64_AUTH_MOVW_GOTOFF_G0,             0x245)
ELF_RELOC(R_AARCH64_AUTH_MOVW_GOTOFF_G0_NC,          0x246)
ELF_RELOC(R_AARCH64_AUTH_MOVW_GOTOFF_G1,             0x247)
ELF_RELOC(R_AARCH64_AUTH_MOVW_GOTOFF_G1_NC,          0x248)
ELF_RELOC(R_AARCH64_AUTH_MOVW_GOTOFF_G2,             0x249)
ELF_RELOC(R_AARCH64_AUTH_MOVW_GOTOFF_G2_NC,          0x24a)
ELF_RELOC(R_AARCH64_AUTH_MOVW_GOTOFF_G3,             0x24b)
ELF_RELOC(R_AARCH64_AUTH_GOT_LD_PREL19,              0x24c)
ELF_RELOC(R_AARCH64_AUTH_LD64_GOTOFF_LO15,           0x24d)
ELF_RELOC(R_AARCH64_AUTH_ADR_GOT_PAGE,               0x24e)
ELF_RELOC(R_AARCH64_AUTH_LD64_GOT_LO12_NC,           0x24f)
ELF_RELOC(R_AARCH64_AUTH_LD64_GOTPAGE_LO15,          0x250)
ELF_RELOC(R_AARCH64_AUTH_GOT_ADD_LO12_NC,            0x251)
ELF_RELOC(R_AARCH64_AUTH_GOT_ADR_PREL_LO21,          0x252)
ELF_RELOC(R_AARCH64_AUTH_TLSDESC_ADR_PAGE21,         0x253)
ELF_RELOC(R_AARCH64_AUTH_TLSDESC_LD64_LO12,          0x254)
ELF_RELOC(R_AARCH64_AUTH_TLSDESC_ADD_LO12,           0x255)
ELF_RELOC(R_AARCH64_AUTH_TLSDESC_CALL,               0x256)

// Dynamic relocations
ELF_RELOC(R_AARCH64_COPY,                            0x400)
ELF_RELOC(R_AARCH64_GLOB_DAT,                        0x401)
ELF_RELOC(R_AARCH64_JUMP_SLOT,                       0x402)
ELF_RELOC(R_AARCH64_RELATIVE,                        0x403)
// 0x404 and 0x405 are now R_AARCH64_TLS_IMPDEF1 and R_AARCH64_TLS_IMPDEF2
// We follow GNU and define TLS_IMPDEF1 as TLS_DTPMOD64 and TLS_IMPDEF2 as
// TLS_DTPREL64
ELF_RELOC(R_AARCH64_TLS_DTPMOD64,                    0x404)
ELF_RELOC(R_AARCH64_TLS_DTPREL64,                    0x405)
ELF_RELOC(R_AARCH64_TLS_TPREL64,                     0x406)
ELF_RELOC(R_AARCH64_TLSDESC,                         0x407)
ELF_RELOC(R_AARCH64_IRELATIVE,                       0x408)
// PAuthABI static and dynamic relocations: defined in pauthabielf64,
// https://github.com/ARM-software/abi-aa
ELF_RELOC(R_AARCH64_AUTH_RELATIVE,                   0x411)
ELF_RELOC(R_AARCH64_AUTH_GLOB_DAT,                   0x412)
ELF_RELOC(R_AARCH64_AUTH_TLSDESC,                    0x413)
ELF_RELOC(R_AARCH64_AUTH_IRELATIVE,                  0x414)
};

#define ARM_THM_ABS32_BDEP(insn,a)  ((insn)+(a))
/* Encoding T1 All versions of the Thumb instruction set. B<c> <label>
 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 |
  1  1  0  1|  cond   |      imm8      |
 imm32 = SignExtend(imm8:'0', 32); */
#define ARM_THM_JUMP8_BDEP(insn,a)  ((((a) & 0x0000001FE)>>1) | ((insn)&~0x00FF))
/* Encoding T2 All versions of the Thumb instruction set. B<c> <label>
 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 |
  1  1  1  0  0|       imm11           |
 imm32 = SignExtend(imm11:'0', 32); */
#define ARM_THM_JUMP11_BDEP(insn,a)  ((((a) & 0x000000FFE)>>1) | ((insn)&~0x07FF))
/* Encoding T3 ARMv7-M: B<c>.W <label>
 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 | 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0|
  1  1  1  1  0| S|  cond |    imm6    |  1  0|J1  0 J2|        imm11         |
  imm32 = SignExtend(S:J2:J1:imm6:imm11:'0', 32); */
#define ARM_THM_JUMP19_BDEP(insn,a) ((((a) & 0x00000FFE)<<15) | (((a) & 0x0003F000)>>12) | (((a) & 0x00040000)<<11) | (((a) & 0x00080000)<< 8) | (((a) & 0x00100000)>>10) | ((insn)&~0x2FFF043F))
#if 1
/* Encoding T4 ARMv7-M: B<c>.W <label>
 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 | 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0|
  1  1  1  1  0| S|      imm10         |  1  0|J1  1 J2|        imm11         |
  I1 = NOT(J1 EOR S); I2 = NOT(J2 EOR S); imm32 = SignExtend(S:I1:I2:imm10:imm11:'0', 32); */
#define ARM_THM_JUMP24_BDEP(insn,a) ((((a) & 0x00000FFE)<<15) | (((a) & 0x003FF000)>>12) | ((~((a)^((a)>>31)) & 0x00400000)<<5) | ((~((a)^((a)>>31)) & 0x00800000)<< 6) | (((a) & 0x01000000)>>14) | ((insn)&~0x2FFF07FFUL))
/* Encoding T1 All versions of the Thumb instruction set: BL<c> <label>
 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 | 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0|
  1  1  1  1  0| S|      imm10         |  1  1|J1  1 J2|        imm11         |
  I1 = NOT(J1 EOR S); I2 = NOT(J2 EOR S); imm32 = SignExtend(S:I1:I2:imm10:imm11:'0', 32); 
  Интересно, на Thumb-2 можно разбить на две инструкции по 16 бит. Кодирование до Thumb-2 J1=J2=1
  */
#define ARM_THM_CALL_BDEP(insn,a)   ((((a) & 0x00000FFE)<<15) | (((a) & 0x003FF000)>>12) | ((~((a)^(a>>31)) & 0x00400000)<<5) | ((~((a)^(a>>31)) & 0x00800000)<< 6) | ((((a) & 0x01000000)>>14) ^ ((insn)&~0x2FFF07FFUL)))
#else// для архитектуры до Thumb-2 J1=J2=1 при адресации 22 бита разницы нет.
#define ARM_THM_JUMP24_BDEP(insn,a)   ((((a) & 0x00000FFE)<<15) | (((a) & 0x003FF000)>>12) | (((a) & 0x01000000)>>14) | ((insn)&~0x07FF07FF))
#define ARM_THM_CALL_BDEP(insn,a)   ((((a) & 0x00000FFE)<<15) | (((a) & 0x003FF000)>>12) | (((a) & 0x01000000)>>14) | ((insn)&~0x07FF07FF))
#endif
#if 0 // отладка
// 80031be:       f000 f93d       bl      800343c
static __attribute__((constructor)) void init_()
{
	// f93df000        bl      800343c
	uint32_t insn = ARM_THM_CALL_BDEP (0xFFFEF7FFUL,(int32_t)(0x800343cUL-0x80031beUL-4));
	printf(":%04x %04x f000 f93d\n ", (uint16_t)insn&0xFFFF, (uint16_t)(insn>>16));
}
#endif

/* Encoding T3 ARMv7-M: MOVW<c> <Rd>,#<imm16>
 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 | 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0|
  1  1  1  1  0| i 1 0|0 1 0 0|  imm4  |  0|  imm3  |    Rd   |     imm8      |
  imm32 = ZeroExtend(imm4:i:imm3:imm8, 32);	*/
#define ARM_THM_MOVW_BDEP(insn,a) ((((a) & 0x0000F000)>>12) | (((a) & 0x00000700)<<20) | (((a)& 0x00000800)>> 1) | (((a) & 0x000000FF)<<16) | ((insn)&~0x70FF040FUL))
/* Encoding T1 ARMv7-M:	MOVT<c> <Rd>,#<imm16>
 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 | 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0|
  1  1  1  1  0| i 1 0|1 1 0 0|  imm4  |  0|  imm3  |    Rd   |     imm8      |
  imm16 = imm4:i:imm3:imm8;	*/
#define ARM_THM_MOVT_BDEP(insn,a) ((((a) & 0xF0000000)>>28) | (((a) & 0x07000000)<< 4) | (((a)& 0x08000000)>>17) | (((a) & 0x00FF0000)>> 0) | ((insn)&~0x70FF040FUL))
int elf_arm_relocate(Elf32_Rel* rel, const Elf32_Sym * symbols, 
		uint8_t *segment, int increment, uint32_t segment_addr)
{
	int n = ELF32_R_SYM(rel->r_info);
	uint8_t * address =  segment + rel->r_offset;
	switch(rel->r_info & 0xFF){
	default:
		return -1;
		break;
	case R_ARM_PREL31: // используется в LLVM и GCC для перемещения непонятно чего
		
		break;
	case R_ARM_TARGET1:// появляется только в разделе .init и .fini
	case R_ARM_ABS32: {//  (S + A) | T
		uint32_t insn = *(uint32_t*)address;
		//printf(" insn= %08x ", insn);
		uint32_t addend = symbols[n].st_value + increment;
		insn = ARM_THM_ABS32_BDEP(insn, addend);
		if(0)printf(" = %08x seg=%d\n", insn, symbols[n].st_shndx);
		*(uint32_t *)address = insn;
	} break;
#if 0
	case R_ARM_THM_MOVW_ABS_NC: {// LLVM для загрузки адреса в регистр, две инструкции (S + A) | T
		uint32_t insn = *(uint32_t*)address;
		uint32_t addend = symbols[n].st_value + increment;
		if ((symbols[n].st_info&0xFF)==STT_FUNC) addend |= 1;
		*(uint32_t*)address = ARM_THM_MOVW_BDEP(insn, addend);// bit deposition MOVW :lower16
	} break;
	case R_ARM_THM_MOVT_ABS: {// LLVM для загрузки адреса в регистр, две инструкции (S + A)
		uint32_t insn = *(uint32_t*)address;
		uint32_t addend = symbols[n].st_value + increment;
		*(uint32_t*)address = ARM_THM_MOVT_BDEP(insn, addend);// bit deposition MOVT :upper16
	} break;
	case R_ARM_THM_JUMP19: { // Thumb32: ((S + A) | T) - P   imm32 = SignExtend(S:J2:J1:imm6:imm11:'0', 32);
		uint32_t insn = *(uint32_t*)address;
		uint32_t addend = symbols[n].st_value + increment-(segment_addr + rel->r_offset +4);
		*(uint32_t*)address = ARM_THM_JUMP19_BDEP(insn, addend);
	} break;
#endif
	case R_ARM_THM_JUMP24: /*{ // Thumb32: ((S + A) | T) - P
		uint32_t insn = *(uint32_t*)address;
		uint32_t addend = symbols[n].st_value + increment-(segment_addr + rel->r_offset +4);
		insn = ARM_THM_JUMP24_BDEP(insn, addend);
		printf(" = %04X %04X\n", insn&0xFFFF, (insn>>16)&0xFFFF );
		*(uint32_t*)address = insn;
	} break;*/
//	case R_ARM_THM_CALL: -- имя переопределено ARM
	case R_ARM_THM_PC22: { // Thumb32: ((S + A) | T) - P
		uint32_t insn = *(uint32_t*)address;
//		printf(" = %04X %04X s.val=%08x sec=%d ", insn&0xFFFF, (insn>>16)&0xFFFF , symbols[n].st_value, symbols[n].st_shndx);
		uint32_t addend = symbols[n].st_value + increment-(segment_addr + rel->r_offset +4);
		insn = ARM_THM_CALL_BDEP(insn, addend);
		if (0) printf(" = %04X %04X seg=%d \n", insn&0xFFFF, (insn>>16)&0xFFFF, symbols[n].st_shndx);
		*(uint32_t*)address = insn;
	} break;
	}
	return 0;
}
// таблицы сопоставления имен
static const Names_t sht_names[] = {
	{SHT_NULL, 		"NULL"},
	{SHT_PROGBITS, 	"PROGBITS"},
	{SHT_SYMTAB, 	"SYMTAB"},
	{SHT_STRTAB, 	"STRTAB"},
	{SHT_RELA, 		"RELA"},
	{SHT_HASH, 		"HASH"},
	{SHT_DYNAMIC, 	"DYNAMIC"},
	{SHT_NOTE, 		"NOTE"},
	{SHT_NOBITS, 	"NOBITS"},
	{SHT_REL, 		"REL"},
	{SHT_SHLIB, 	"SHLIB"},
	{SHT_DYNSYM, 	"DYNSYM"},
	{SHT_NUM, 		"NUM"},
	{SHT_INIT_ARRAY,		"INIT_ARRAY"},
	{SHT_FINI_ARRAY,		"FINI_ARRAY"},
	{SHT_PREINIT_ARRAY,		"PREINIT"},
	{SHT_GROUP,				"GROUP"},
	{SHT_SYMTAB_SHNDX, 		"_SHNDX"},
	{SHT_RELR,				"RELR"},
	{SHT_GNU_ATTRIBUTES,	"GNU_ATTR"},
	{SHT_GNU_HASH, 			"GNU_HASH"},
	{SHT_GNU_LIBLIST,		"GNU_LIBS"},
	{SHT_GNU_verdef, 		"GNU_verdef"},
	{SHT_GNU_verneed,		"GNU_verneed"},
	{SHT_GNU_versym, 		"GNU_versym"},
	{SHT_ARM_EXIDX, 		"ARM_EXIDX"},
	{SHT_ARM_ATTRIBUTES, 	"ARM_ATTR"},

};
static const Names_t shn_names[] = {
	{SHN_UNDEF,  "UND"},
	{SHN_ABS, 	 "ABS"},
	{SHN_COMMON, "COM"},
};
static const Names_t stb_names[] = {
	{STB_LOCAL,  "LOCAL"},
	{STB_GLOBAL, "GLOBAL"},
	{STB_WEAK,   "WEAK"},
};
static const Names_t machine_names[] = {
	{EM_386,        "i386"},
	{EM_MIPS,       "mips"},
	{EM_PPC,        "ppc"},
	{EM_PPC64,      "ppc64"},
	{EM_S390,       "s390"},
	{EM_ARM, 		"arm"},
	{EM_X86_64, 	"x86-64"},
	{EM_AARCH64, 	"aarch64"},
	{EM_AMDGPU,		"amdgpu"},
	{EM_RISCV,    	"riscv"},
	{EM_BPF,		"bpf"},
	{EM_LOONGARCH,  "loongarch"},
//	{EM_SH,         "sh"},
//	{EM_ARC, 		"arc"},
//	{EM_SPARCV9,    "sparc64"},
//	{EM_OPENRISC,   "openrisc"},
};
static const Names_t type_names[] = {
	{ET_NONE,  "No file type"},
	{ET_REL,   "Relocatable file"},
	{ET_EXEC,  "Executable file"},
	{ET_DYN,   "Shared object file"},
	{ET_CORE,  "Core file"},
};
static const Names_t stt_names[] = {
	{STT_NOTYPE,  "NOTYPE"},
	{STT_OBJECT,  "OBJECT"},
	{STT_FUNC,    "FUNC"},
	{STT_SECTION, "SECTION"},
	{STT_FILE,    "FILE"},
};
static const Names_t dt_names[] = {
	{DT_NULL,    "NULL"},
	{DT_NEEDED,  "NEEDED"},
	{DT_PLTRELSZ,"PLTRELSZ"},
	{DT_PLTGOT,  "PLTGOT"},
	{DT_HASH,  	 "HASH"},
	{DT_STRTAB,  "STRTAB"},
	{DT_SYMTAB,  "SYMTAB"},
	{DT_RELA,    "RELA"},
	{DT_RELASZ,  "RELASZ"},
	{DT_RELAENT, "RELAENT"},
	{DT_STRSZ,   "STRSZ"},
	{DT_SYMENT,  "SYMENT"},
	{DT_INIT,  	 "INIT"},
	{DT_FINI,  	 "FINI"},
	{DT_SONAME,  "SONAME"},
	{DT_RPATH,   "RPATH"},
	{DT_SYMBOLIC,"SYMBOLIC"},
	{DT_REL,     "REL"},
	{DT_RELSZ,   "RELSZ"},
	{DT_RELENT,  "RELENT"},
	{DT_PLTREL,  "PLTREL"},
	{DT_DEBUG,   "DEBUG"},
	{DT_TEXTREL, "TEXTREL"},
	{DT_JMPREL,  "JMPREL"},
	{DT_BIND_NOW,"BIND_NOW"},
	{DT_INIT_ARRAY,	"INIT_ARRAY"},
	{DT_FINI_ARRAY,	"FINI_ARRAY"},
	{DT_INIT_ARRAYSZ,"INIT_ARRAYSZ"},
	{DT_FINI_ARRAYSZ,"FINI_ARRAYSZ"},
	{DT_RUNPATH,	"RUNPATH"},
	{DT_FLAGS,		"FLAGS"},
	{DT_ENCODING,	"ENCODING"},
	{DT_PREINIT_ARRAY,"PREINIT_ARRAY"},
	{DT_PREINIT_ARRAYSZ,"PREINIT_ARRAYSZ"},
	{DT_GNU_HASH, 	"GNU_HASH"},
	{DT_VERSYM, 	"VERSYM"},
	{DT_RELACOUNT, 	"RELACOUNT"},
	{DT_RELCOUNT, 	"RELCOUNT"},
	{DT_FLAGS_1,	"FLAGS_1"},
	{DT_VERDEF, 	"VERDEF"},
	{DT_VERDEFNUM, 	"VERDEFNUM"},
	{DT_VERNEED, 	"VERNEED"},
	{DT_VERNEEDNUM, "VERNEEDNUM"},

};
static void* elf_section_load(FILE* fp, off_t offset, size_t size)
	__attribute__((noinline))
	__attribute__((nonnull(1)))
	__attribute__((malloc, malloc(free, 1)))
	__attribute__((warn_unused_result));

static void* elf_section_load(FILE* fp, off_t offset, size_t size) {
	fseeko(fp, offset, SEEK_SET);
	void* section = malloc(size);
	fread(section, 1, size, fp);
	return section;
}
/*! \brief Поиск имени по таблице */
// bsearch(uint32_tconst void *key, const void *base, size_t num, size_t size,
//              int (*cmp)(const void *key, const void *))
static const char * get_name(uint32_t key, const Names_t * names, size_t num) {
	size_t l = 0, u = num;
	while (l < u) {
		register const size_t mid = (l + u)>>1;
		register int result = key - names[mid].key;
		if (result < 0)
			u = mid;
		else if (result > 0)
			l = mid + 1;
		else
			return names[mid].name;
	}
	return NULL;
}
#define NAMES(arr) arr, sizeof(arr)/sizeof(Names_t)

static const char *yname(const char *s)
{
	return s ? s : "";
}
static void y_sh_flags(unsigned long flags, char out[4])
{
	int n = 0;
	if (flags & SHF_WRITE) out[n++] = 'W';
	if (flags & SHF_ALLOC) out[n++] = 'A';
	if (flags & SHF_EXECINSTR) out[n++] = 'X';
	out[n] = '\0';
}
static void y_ph_flags(unsigned flags, char out[4])
{
	int n = 0;
	if (flags & PF_R) out[n++] = 'R';
	if (flags & PF_W) out[n++] = 'W';
	if (flags & PF_X) out[n++] = 'X';
	out[n] = '\0';
}
static void y_verneed(const char *sec, Elf64_Verneed *verneed, const char *strings)
{
	int nver = 0;
	Elf64_Verneed *v = verneed;
	for (;;) {
		nver++;
		if (v->vn_next == 0) break;
		v = (Elf64_Verneed *)((char *)v + v->vn_next);
	}
	printf("Version needed '%s': # %d\n", sec, nver);
	printf("  No  shared lib            Needed Version\n");
	for (int i = 0; i < nver; i++) {
		const char *libname = strings + verneed->vn_file;
		char vers[512];
		size_t o = 0;
		vers[0] = '\0';
		Elf64_Vernaux *veraux = (Elf64_Vernaux *)((char *)verneed + verneed->vn_aux);
		for (int k = 0; k < verneed->vn_cnt; k++) {
			const char *vername = strings + veraux->vna_name;
			int wr = snprintf(vers + o, sizeof vers - o, "%s%s", o ? "  " : "", vername);
			if (wr < 0 || (size_t)wr >= sizeof vers - o) break;
			o += (size_t)wr;
			if (veraux->vna_next == 0) break;
			veraux = (Elf64_Vernaux *)((char *)veraux + veraux->vna_next);
		}
		printf("  %-3d %-20s %s\n", i, libname, vers);
		if (verneed->vn_next == 0) break;
		verneed = (Elf64_Verneed *)((char *)verneed + verneed->vn_next);
	}
	printf("%s\n", "");
}


typedef struct _MainOptions MainOptions;
struct _MainOptions {
    char * input_file;
    char * output_file;
    char * config_file;
    char * kernel;
    int file_header;
    int program_headers;
    int section_headers;
    int relocations;
    int symbols;
    int dynamic;
    int needed;
    int comments;
    int all  ;
    int verbose  ;
    int version  ;
    int overwrite;
};
static MainOptions options = {
    .input_file = NULL,
    .output_file = NULL,
    .config_file = "a.conf",
    .kernel = "test",
};
static GOptionEntry entries[] =
{
  { "input",  'i', 0, G_OPTION_ARG_FILENAME, &options.input_file,  "input ELF32 filename", 	"*.elf, *.so, *.exe, *.o" },
  { "output", 'o', 0, G_OPTION_ARG_FILENAME, &options.output_file, "output ELF32 filename", "*.o" },
  { "config", 'c', 0, G_OPTION_ARG_FILENAME, &options.config_file, "config file name", 		"*.conf" },
  { "all", 'a', 0,  G_OPTION_ARG_NONE, &options.all, "show all info", NULL },
  { "file-header", 'h', 0,  G_OPTION_ARG_NONE, &options.file_header, "show ELF file header", NULL },
  { "program-headers", 'l', 0,  G_OPTION_ARG_NONE, &options.program_headers, "show program headers", NULL },
  { "section-headers", 'S', 0,  G_OPTION_ARG_NONE, &options.section_headers, "show section headers", NULL },
  { "relocs",  'r', 0,  G_OPTION_ARG_NONE, &options.relocations, "show relocations", NULL },
  { "symbols", 's', 0,  G_OPTION_ARG_NONE, &options.symbols, "show symbol table", NULL },
  { "dynamic", 'd', 0,  G_OPTION_ARG_NONE, &options.dynamic, "show dynamic table", NULL },
  { "needed",  'n', 0,  G_OPTION_ARG_NONE, &options.needed,  "show needed libs", NULL },
  { "comments",'C', 0,  G_OPTION_ARG_NONE, &options.comments, "show commens", NULL },
  { "overwrite",'O', 0,  G_OPTION_ARG_NONE, &options.overwrite, "overwtite output", NULL },
  { "verbose", 'v', 0, G_OPTION_ARG_NONE, &options.verbose, "Be verbose", NULL },
  { "version", 'V', 0, G_OPTION_ARG_NONE, &options.version, "program info", NULL },
  { NULL }
};

static size_t ar_size2ul (char* s, char** tail, int n)
{
	size_t v = 0;
	int i;
	for(i=0;i<n;i++){
		if (s[i]<='9' && s[i]>='0') {// _isdigit()
			v = v*10  + (s[i] -'0');
		} else break;
	}
	if (tail) *tail = s+i;
	return v;
}
struct _Elf32_ctx {	  // контекст разбора
	Elf32_Ehdr header;
	Elf32_Shdr *shdr; // таблица секций
	char* 	shstrtab; // таблица имен секций
};
struct _Elf64_ctx {
	Elf64_Ehdr header;
	Elf64_Shdr *shdr; // таблица секций
	char* 	shstrtab; // таблица имен секций
};
static int elf64_section_id(struct _Elf64_ctx* elf, unsigned int type_id, char* name)
{
	if (elf->shdr==NULL) return -1;
	for (int i=0; i< elf->header.e_shnum; i++){
		if (elf->shdr[i].sh_type == type_id && _strcmp(name, elf->shstrtab + elf->shdr[i].sh_name)==0) 
			return i;
	}
	return -1;
}
static int elf32_section_id(struct _Elf32_ctx* elf, unsigned int type_id, char* name)
{
	if (elf->shdr==NULL) return -1;
	for (int i=0; i< elf->header.e_shnum; i++){
		if (elf->shdr[i].sh_type == type_id && _strcmp(name, elf->shstrtab + elf->shdr[i].sh_name)==0) 
			return i;
	}
	return -1;
}
static int elf32_section_index(struct _Elf32_ctx* elf, const char* name)
{
	if (elf->shdr==NULL) return -1;
	for (int i=0; i< elf->header.e_shnum; i++){
		if (_strcmp(elf->shstrtab + elf->shdr[i].sh_name, name)==0) 
			return i;
	}
	return -1;
}
// перенести в glib
/* CUDA кладёт ядра в .nv_fatbin.
   Запись: magic 0xBA55ED50, version, headerSize, fatSize.
   Следующая запись сразу за headerSize+fatSize. Код внутри сжат. */
static void elf64_cuda_fatbin(FILE *fp, struct _Elf64_ctx *elf)
{
	struct __attribute__((packed)) fat_header {
		uint32_t magic;
		uint16_t version;
		uint16_t header_size;
		uint64_t fat_size;
	};
	
	if (elf->shdr == NULL || elf->shstrtab == NULL) return;
	for (int i = 0; i < elf->header.e_shnum; i++) {
		const char *name = elf->shstrtab + elf->shdr[i].sh_name;
		if (_strcmp(name, ".nv_fatbin") != 0) continue;
		Elf64_Shdr *s = &elf->shdr[i];
		unsigned char *buf = elf_section_load(fp, s->sh_offset, s->sh_size);
		if (buf == NULL) return;
		size_t nimg = 0;
		size_t at = 0;
		while (at + sizeof(struct fat_header) <= s->sh_size) {
			const struct fat_header *hdr = (const struct fat_header *)(buf + at);
			if (hdr->magic != 0xBA55ED50u) break;
			if (hdr->header_size < sizeof(struct fat_header) ||
			    hdr->header_size > s->sh_size - at ||
			    hdr->fat_size > s->sh_size - at - hdr->header_size) {
				break;
			}
			nimg++;
			at += hdr->header_size + hdr->fat_size;
		}
		printf("CUDA fatbin: section %zu bytes, images %zu, walked %zu\n",
			(size_t) s->sh_size, nimg, at);
		free(buf);
	}
}


int g_str_has_suffix(const char  *str, const char  *suffix) {
	int str_len = _strlen(str);
	int suffix_len = _strlen(suffix);
	if (str_len < suffix_len)
		return 0;
	return _strcmp (str + str_len - suffix_len, suffix) == 0;
}

int applet_elf (int argc, char **argv)
{

	GOptionContext *opt_context;
    opt_context = g_option_context_new ("- command line interface");
    g_option_context_add_main_entries (opt_context, entries, NULL/*GETTEXT_PACKAGE*/);
    if (!g_option_context_parse (opt_context, &argc, &argv, NULL))
    {
        //printf ("option parsing failed: %s\n", error->message);
        _Exit(1);
    }
    g_option_context_free (opt_context);
	if (options.version) {
		printf ("version: ELF v0.04 (c) 2026, Anatoly Georgievski\n");
	}
	if (options.input_file==NULL) return 0;
	FILE* fp = fopen(options.input_file, "rb");
	if (fp==NULL) return 0;
	if (g_str_has_suffix(options.input_file, ".a")){// библиотеки

#define   ARMAG   "!<arch>\n" /* magic string */
#define  SARMAG  8            /* length of magic string */ 
#define  ARFMAG    "`\n"      /* header trailer string */ 

struct _AR_hdr {              /* file member header */ 
	char    ar_name[16];      /* '/' terminated file member name */ 
	char    ar_date[12];      /* file member date */ 
	char    ar_uid[6];        /* file member user identification */ 
	char    ar_gid[6];        /* file member group identification */ 
	char    ar_mode[8];       /* file member mode (octal) */ 
	char    ar_size[10];      /* file member size */ 
	char    ar_fmag[2];       /* header trailer string */ 
}; 
typedef struct _Elf_Arsym Elf_Arsym_t;
struct _Elf_Arsym {
	char * as_name;
	off_t  as_off;
	unsigned long as_hash;
};

		struct _AR_hdr file_hdr;
		char str[16];
		size_t size = fread( str, 1, SARMAG, fp);
		if (size!=SARMAG || strncmp(str, ARMAG, SARMAG)!=0) return 0;
		printf("AR file '%s'\n", options.input_file);
		char* ar_symbols=NULL;
		char* ar_strings=NULL;
		Elf_Arsym_t * ar_symtab = NULL;
		size = fread(&file_hdr, 1, sizeof(struct _AR_hdr), fp);
		if (file_hdr.ar_name[0]=='/' && file_hdr.ar_name[1]==' ') {
			printf(" symbols: '%-16.16s', size=%10.10s\n", file_hdr.ar_name, file_hdr.ar_size);
			size = ar_size2ul(file_hdr.ar_size, NULL, 10);
			ar_symbols = malloc(size);
			size = fread(ar_symbols, 1, size, fp);
			int ar_sym_num = _ntohl(*(uint32_t*)ar_symbols);
			printf(" ..count = %d\n", ar_sym_num);
			ar_symtab = malloc((ar_sym_num)* sizeof(Elf_Arsym_t));
			int i;
			uint32_t *ar_offtab = (void*)(ar_symbols+4);
			for (i=0;i<ar_sym_num; i++) {
				ar_symtab[i].as_off = _ntohl(ar_offtab[i]);
//				ar_symtab[i].as_name = NULL;
			}
			//ar_symtab[i].as_off=0;
			char * s = (void*)&ar_offtab[i];
			for (i=0; i<ar_sym_num; i++) {
				ar_symtab[i].as_name = s;
				ar_symtab[i].as_hash = elf_hash(s);
				printf(" %4d: %-32.32s : %ld\n", i, s, ar_symtab[i].as_off);
				s+=strlen(s)+1;
			}
			//ar_symtab[i].as_name = NULL;
			/*... На этом разбор библиотеки в формате AR закончен
				В результате можно создать хеш таблицу для быстрого доступа к элементам массива
				
			 */
		} else return 0;
if (0){
		size = fread(&file_hdr, 1, sizeof(struct _AR_hdr), fp);
		if (file_hdr.ar_name[0]=='/' && file_hdr.ar_name[1]=='/' && file_hdr.ar_name[2]==' ') {
			printf(" strings: '%-16.16s', size=%10.10s\n", file_hdr.ar_name, file_hdr.ar_size);
			size = ar_size2ul(file_hdr.ar_size, NULL, 10);
			ar_strings = malloc(size);
			size = fread(ar_strings, 1, size, fp);
			
		} else {
			printf(" fail next header %-10.10s\n", file_hdr.ar_name);
			return 0;
		}
}	
		int count=1000;
		while (!feof(fp) && --count){
			size = fread(&file_hdr, 1, sizeof(struct _AR_hdr), fp);
			if (size!= sizeof(struct _AR_hdr)) break;
			if (file_hdr.ar_name[0]=='/' && file_hdr.ar_name[1]=='/' && file_hdr.ar_name[2]==' ') {
				printf(" strings: '%-16.16s', size=%10.10s\n", file_hdr.ar_name, file_hdr.ar_size);
				size = ar_size2ul(file_hdr.ar_size, NULL, 10);
				ar_strings = realloc(ar_strings, size);
				size = fread(ar_strings, 1, size, fp);
				continue;
			}


			char* name;
			int name_size;
			if (file_hdr.ar_name[0]=='/'){
				uint32_t off = ar_size2ul(file_hdr.ar_name+1, NULL, 10);
				name = ar_strings+off;
				char* s = name;
				while (s[0]!='/' && s[1]!='\n')s++;
				name_size = s-name+1;
			} else {
				name = file_hdr.ar_name;
				name_size = 16;
			}
//			fpos_t pos;
//			fgetpos(fp, &pos);
			off_t offs = ftello(fp);
			printf(" file: '%-36.*s': %-6zd size=%10.10s\n", name_size, name, offs-sizeof(struct _AR_hdr), file_hdr.ar_size);
			size = ar_size2ul(file_hdr.ar_size, NULL, 10);
//			pos += size;// символ завешения
			if (fseeko(fp, size, SEEK_CUR)!=0) break;
			//if (fsetpos(fp, &pos)!=0) break;
		}
		if (ar_symtab) free(ar_symtab);
		if (ar_symbols)free(ar_symbols);
		if (ar_strings)free(ar_strings);
		return 0;
	}
	
	struct _E_indent e_ident;
	size_t size = fread( &e_ident, 1, sizeof(struct _E_indent), fp);
	if (!(size==sizeof(struct _E_indent))) return 0;

	if (!(e_ident.magic==EI_MAGIC)) {
		printf("No Elf32 Magic (%08X)\n", e_ident.magic);
		return 0;
	}
/*!
Порядок разбора:
1. Выделить заголовок формата, убедиться что это ELF32 для данной платформы, перемещаемый, загружаемый и т.д отвечает цели. Содержит таблицу секций и/или таблицу программ.
2. Загрузить таблицу секций.
*/
	if (options.file_header || options.all) {// отобразить заголовок
			printf("Header:\n");
			printf("  file: '%s'\n", options.input_file ? options.input_file : "");
			printf("  Magic: %08X\n",e_ident.magic);
			printf("  Class: %s\n",  e_ident.class==1?"ELF32": "ELF64");
			printf("  Data : %s\n",  e_ident.data==1?"LSB": "MSB");
			printf("  Version: %s\n", e_ident.version==1?"1 (current)": "unknown");
			printf("  OS/ABI : %s\n", e_ident.os_abi==0?"UNIX - System V":"unknown");
			printf("  ABI version: %d\n", e_ident.abi_version);
	}
	if (e_ident.class==ELFCLASS64) {// структура совпадает, но размеры полей другие
		struct _Elf64_ctx elf = {.shdr = NULL, .shstrtab = NULL};
		fseeko(fp, 0, SEEK_SET);
		size_t size = fread( &elf.header, 1, sizeof(Elf64_Ehdr), fp);
		if (!(size==sizeof(Elf64_Ehdr))) return 0;
		if (options.file_header || options.all) {
			printf("  Type:    (%d) %s\n",    elf.header.e_type, yname(get_name(elf.header.e_type, NAMES(type_names))));
			printf("  Machine: (%d) %s\n",   elf.header.e_machine, yname(get_name(elf.header.e_machine, NAMES(machine_names))));
			printf("  Version:  %d\n",        elf.header.e_version);
			printf("  Program offset: %"PRIu64"\n", elf.header.e_phoff);
			printf("  Section offset: %"PRIu64"\n", elf.header.e_shoff);
			printf("  Flags: 0x%08X\n",    elf.header.e_flags);//  Version5 EABI
			printf("  This hdr size:  %d\n",  elf.header.e_ehsize);
			printf("  Program header size:  %d\n",    elf.header.e_phentsize);
			printf("  Number of Program hdrs:  %d\n",   elf.header.e_phnum);
			printf("  Section header size   :  %d\n",    elf.header.e_shentsize);
			printf("  Number of Section hdrs:  %d\n",   elf.header.e_shnum);
			printf("  Section hdr str table :  %d\n",    elf.header.e_shstrndx);// путая строка 
		}
		elf.shdr = elf_section_load(fp, elf.header.e_shoff, elf.header.e_shnum * sizeof(Elf64_Shdr));
		Elf64_Shdr* shdr = elf.shdr;
		if (elf.header.e_shstrndx) // таблица строк может отсутствовать
			elf.shstrtab = elf_section_load(fp, shdr[elf.header.e_shstrndx].sh_offset, shdr[elf.header.e_shstrndx].sh_size);

		elf64_cuda_fatbin(fp, &elf);

		if ((options.section_headers || options.all) && elf.header.e_shoff!=0 && elf.header.e_shentsize==sizeof(Elf64_Shdr)) {// отобразить таблицу секций
			printf("Section headers: # %d\n", elf.header.e_shnum);
			printf("  [No]  Name                 Type         Address   Offset  Size    ES  Flg  Ln  Inf  Al\n");
			for (int i=0; i<elf.header.e_shnum; i++){
				char flg[4];
				y_sh_flags(shdr[i].sh_flags, flg);
				printf("  [%2d]  %-20s %-12s %08"PRIx64"  %06"PRIx64"  %06"PRIx64"  %02"PRIx64"  %-3s  %2d  %3d  %2"PRIu64"\n",
					i, yname(elf.shstrtab+shdr[i].sh_name),
					yname(get_name(shdr[i].sh_type, NAMES(sht_names))),
					shdr[i].sh_addr, shdr[i].sh_offset, shdr[i].sh_size,
					shdr[i].sh_entsize, flg,
					shdr[i].sh_link, shdr[i].sh_info, shdr[i].sh_addralign);
			}
			printf("%s\n", "");
		}
		if ((options.program_headers || options.all) && elf.header.e_phoff!=0) {// загрузить заголовки программ
			printf("Program headers: # %d\n", elf.header.e_phnum);
			printf("  Type       Offset    Virt.addr   Phys.addr   File sz  Mem.sz   Flg  Align\n");
			Elf64_Phdr* phdr= elf_section_load(fp, elf.header.e_phoff, elf.header.e_phnum * sizeof(Elf64_Phdr));
			for (int i=0; i<elf.header.e_phnum; i++){
				char flg[4];
				y_ph_flags(phdr[i].p_flags, flg);
				printf("  %-10s 0x%06"PRIx64"  0x%08"PRIx64"  0x%08"PRIx64"  0x%05"PRIx64"  0x%05"PRIx64"  %-3s  0x%"PRIx64"\n",
					yname(get_name(phdr[i].p_type, NAMES(pt_names))),
					phdr[i].p_offset, phdr[i].p_vaddr, phdr[i].p_paddr,
					phdr[i].p_filesz, phdr[i].p_memsz, flg, phdr[i].p_align);
			}
			free(phdr);
			printf("%s\n", "");
		}
		char* strings = NULL; 
		int idx = elf64_section_id(&elf, SHT_STRTAB, ".dynstr");
		if (idx >= 0)
			strings = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
		if ((options.needed || options.all) && strings) {
			Elf64_Verneed* verneed = NULL;
			int idx = elf64_section_id(&elf, SHT_GNU_verneed, ".gnu.version_r");
			if (idx >= 0)
				verneed = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
			if (verneed)
				y_verneed(elf.shstrtab+shdr[idx].sh_name, verneed, strings);
		}
		Elf64_Dyn* tags    = NULL;
		idx = elf64_section_id(&elf, SHT_DYNAMIC, ".dynamic");
		if (idx >= 0){
			tags = elf_section_load(fp, elf.shdr[idx].sh_offset, elf.shdr[idx].sh_size);
		}
		if ((options.symbols || options.all) && tags!=NULL && strings!=NULL) {
			printf("Dynamic '%s': # %d\n",
				elf.shstrtab + elf.shdr[idx].sh_name,
				(int)(shdr[idx].sh_size/sizeof(Elf64_Dyn)));
			printf("  Tag           tag_id      Name/Value\n");
			for (unsigned int i=0; i<shdr[idx].sh_size/sizeof(Elf64_Dyn); i++){
				const char* name = yname(get_name(tags[i].d_tag, NAMES(dt_names)));
				if (tags[i].d_tag==DT_NEEDED) {
					const char* libname = (const char*)(strings + tags[i].d_un.d_val);
					printf("  %-14s %-12s %s\n", name, "", libname);
				} else
					printf("  %-14s %-12"PRId64" 0x%"PRIx64"\n", name, tags[i].d_tag, tags[i].d_un.d_val);
				if (tags[i].d_tag==DT_NULL) break;
			}
			printf("%s\n", "");
		}
		ElfHash_t* htable  = NULL;
		ElfGnuHash_t* gnu_htable  = NULL;
		Elf64_Sym* symbols = NULL;
		idx = elf64_section_id(&elf, SHT_HASH, 	 ".hash");
		if (idx >= 0) {
			htable  = elf_section_load(fp, elf.shdr[idx].sh_offset, elf.shdr[idx].sh_size);
			printf("HTable: nbuckets=%d, nchain=%d\n", htable->nbucket, htable->nchain);
		}
		idx = elf64_section_id(&elf, SHT_GNU_HASH, 	 ".gnu.hash");
		if (idx >= 0) {
			gnu_htable  = elf_section_load(fp, elf.shdr[idx].sh_offset, elf.shdr[idx].sh_size);
			/* .gnu.hash — альтернативный поиск символа. Не сделан.
			   Для больших библиотек. Для POSIX нормой остаётся .hash. */
			USED(gnu_htable);
		}

		idx = elf64_section_id(&elf, SHT_STRTAB, ".dynstr");
		if (idx >= 0) {
			strings = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
		}	
		idx = elf64_section_id(&elf, SHT_DYNSYM, ".dynsym");// по типу искать
		if (idx >= 0) {
			symbols = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
		} else {
			idx = elf64_section_id(&elf, SHT_SYMTAB, ".symtab");// по типу искать
			if (idx >= 0) {
				symbols = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
			}
		}
		if ((options.symbols || options.all) && symbols!=NULL && strings!=NULL) {// построить таблицу символов
			printf("Symbol table '%s': # %d\n",
				elf.shstrtab + elf.shdr[idx].sh_name,
				(int)(shdr[idx].sh_size/sizeof(Elf64_Sym)));
			printf("  No  Value     Size  Type    Bind    Ndx   Name\n");
			char buf[12];
			for (unsigned int i=0; i<shdr[idx].sh_size/sizeof(Elf64_Sym); i++){
				const char* shn = get_name(symbols[i].st_shndx, NAMES(shn_names));
				if (shn==NULL) {
					sprintf(buf, "%d",symbols[i].st_shndx);
					shn = buf;
				}
				const char * name = ELF32_ST_TYPE(symbols[i].st_info)==STT_SECTION?
					elf.shstrtab+shdr[symbols[i].st_shndx].sh_name:
					strings+symbols[i].st_name;
				printf("  %-3d %08"PRIx64"  %-5"PRId64" %-7s %-7s %-4s %s\n", i,
					symbols[i].st_value, symbols[i].st_size,
					yname(get_name(ELF32_ST_TYPE(symbols[i].st_info), NAMES(stt_names))),
					yname(get_name(ELF32_ST_BIND(symbols[i].st_info), NAMES(stb_names))),
					shn, yname(name));
				
				// проверить hash
				if (0 && symbols[i].st_name!=0 && htable!=NULL) {
					uint32_t k = elf64_hashtable_lookup(htable, name, symbols, strings);
					if (k==STN_UNDEF) printf("hash fail.. '%s' (%d)\n", name, ELF32_ST_TYPE(symbols[i].st_info));
					else printf("hash '%s' ..ok\n", strings+symbols[k].st_name);
				}
			}
			printf("%s\n", "");
		}
		if ((options.relocations || options.all) && shdr!=NULL && elf.shstrtab!=NULL && symbols!=NULL)// relocate sections
		for (idx=0; idx< elf.header.e_shnum; idx++) {
			if (shdr[idx].sh_type == SHT_REL) {// для каждой секци подобного типа
				printf("Relocs '%s': # offset 0x%"PRIx64", %u\n",
					elf.shstrtab+shdr[idx].sh_name,
					shdr[idx].sh_offset, (unsigned)(shdr[idx].sh_size/sizeof(Elf64_Rel)));
				printf("  Offset    Info        Type               symbol_value  symbol_type  shndx  Name\n");
				Elf64_Rel * rel = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
				uint8_t* segment = NULL;
				/* segment_addr — sh_addr секции. P = адрес команды.
				   AArch64, x86_64, RISC-V: addend = S + A - P. Сдвига +4 нет. */
				Elf64_Addr segment_addr = 0;
				if (_strcmp(elf.shstrtab+shdr[idx].sh_name, ".rel.dyn")==0 ){
					//section_id(SHT_PROGBITS, name+4)
				} else
				if (shdr[idx-1].sh_type == SHT_PROGBITS) {// можно найти путем section_id(SHT_PROGBITS, name+4)
					segment = elf_section_load(fp, shdr[idx-1].sh_offset, shdr[idx-1].sh_size);
					segment_addr = shdr[idx-1].sh_addr;
				}
				for (unsigned int i=0; i< shdr[idx].sh_size/sizeof(Elf64_Rel); i++){
					int n = ELF64_R_SYM(rel[i].r_info);// идентификатор символа
					printf("  %08"PRIx64"  %08"PRIx64"  %-18s %08"PRIx64"      %-12s %d      %s\n",
						rel[i].r_offset, rel[i].r_info,
						yname(get_name(rel[i].r_info & 0xFFFF, NAMES(rel_type_names))),
						symbols[n].st_value,
						yname(get_name(ELF32_ST_TYPE(symbols[n].st_info), NAMES(stt_names))),
						symbols[n].st_shndx,
						yname(ELF32_ST_TYPE(symbols[n].st_info)==STT_SECTION?
							elf.shstrtab+shdr[symbols[n].st_shndx].sh_name:
							strings +symbols[n].st_name));
					if (segment ) {// && symbols[i].st_shndx != SHN_UNDEF
						int n = ELF64_R_SYM(rel[i].r_info);
						Elf64_Addr symbol_value = symbols[n].st_value;
						if (symbols[n].st_shndx < elf.header.e_shnum) {
							symbol_value += shdr[symbols[n].st_shndx].sh_addr;// адрес сегмента в котором расположен символ
						} else 
						if (symbols[n].st_shndx==SHN_UNDEF) 
							continue;
						else {
							// ABS COM
						}
						/* addend = S + A - P, P = адрес команды, без +4 */
						USED(segment_addr);
					}
				}
				printf("%s\n", "");
				if (segment) free(segment);
				free(rel);
			}
			if (shdr[idx].sh_type == SHT_RELA) {
				printf("Relocs '%s': # offset 0x%"PRIx64", %u\n",
					elf.shstrtab+shdr[idx].sh_name,
					shdr[idx].sh_offset, (unsigned)(shdr[idx].sh_size/sizeof(Elf64_Rela)));
				printf("  Offset    Info        Addend    Type               symbol_value  symbol_type  shndx  Name\n");
				Elf64_Rela * rel = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
				uint8_t* segment = NULL;
				if (_strcmp(elf.shstrtab+shdr[idx].sh_name, ".rela.dyn")==0 ){
				} else 
				if (_strcmp(elf.shstrtab+shdr[idx].sh_name, ".rela.plt")==0 ){
					//section_id(SHT_PROGBITS, ".plt");
				}
				const Names_t* rel_names = NULL;
				size_t   rel_sz = 0;
				switch(elf.header.e_machine) {// выбор таблицы имен для платформы
				case EM_X86_64: 
					rel_names = rela_type_names_x86_64; 
					rel_sz = NAMES_SIZE(rela_type_names_x86_64); 
					break;
				case EM_AARCH64: 
					rel_names = rela_type_names_aarch64; 
					rel_sz = NAMES_SIZE(rela_type_names_aarch64); 
					break;
				case EM_RISCV:
					rel_names = rela_type_names_riscv;
					rel_sz = NAMES_SIZE(rela_type_names_riscv);
					break;
				default:
					break;
				}
				for (unsigned int i=0; i< shdr[idx].sh_size/sizeof(Elf64_Rela); i++){
					int n = ELF64_R_SYM(rel[i].r_info);// идентификатор символа
					printf("  %08"PRIx64"  %010"PRIx64"  %08"PRIx64"  %-18s %08"PRIx64"      %-12s %d      %s\n",
						rel[i].r_offset, rel[i].r_info, rel[i].r_addend,
						yname(rel_names?get_name(rel[i].r_info & 0xFFFF, rel_names, rel_sz):"unknown"),
						symbols[n].st_value,
						yname(get_name(ELF32_ST_TYPE(symbols[n].st_info), NAMES(stt_names))),
						symbols[n].st_shndx,
						yname(ELF32_ST_TYPE(symbols[n].st_info)==STT_SECTION?
							elf.shstrtab+shdr[symbols[n].st_shndx].sh_name:
							strings +symbols[n].st_name));
					if (segment ) {// && symbols[i].st_shndx != SHN_UNDEF
						int n = ELF64_R_SYM(rel[i].r_info);
						Elf64_Addr symbol_value = symbols[n].st_value;
						if (symbols[n].st_shndx < elf.header.e_shnum) {
							symbol_value += shdr[symbols[n].st_shndx].sh_addr;// адрес сегмента в котором расположен символ
						} else 
						if (symbols[n].st_shndx==SHN_UNDEF) 
							continue;
						else {
							// ABS COM
						}
					}
				}
				printf("%s\n", "");
				free(rel);
			}
		}
		free(elf.shstrtab);
		free(elf.shdr);
		free(symbols);
		free(strings);

// https://github.com/llvm/llvm-project/blob/main/llvm/include/llvm/BinaryFormat/ELFRelocs/AArch64.def

	} else
	if (e_ident.class==ELFCLASS32) {
		struct _Elf32_ctx elf = {.shdr = NULL, .shstrtab = NULL};
		fseeko(fp, 0, SEEK_SET);
		size_t size = fread( &elf.header, 1, sizeof(Elf32_Ehdr), fp);
		if (!(size==sizeof(Elf32_Ehdr))) return 0;
		if (options.file_header || options.all) {
			printf("  Type:    (%d) %s\n", elf.header.e_type, yname(get_name(elf.header.e_type, NAMES(type_names))));
			printf("  Machine:  (%d) %s\n",   elf.header.e_machine, yname(get_name(elf.header.e_machine, NAMES(machine_names))));
			printf("  Version:  %d\n",        elf.header.e_version);
			printf("  Program offset:  %d\n", elf.header.e_phoff);
			printf("  Section offset:  %d\n", elf.header.e_shoff);
			printf("  Flags:    0x%08X\n",    elf.header.e_flags);//  Version5 EABI
			printf("  This hdr size:  %d\n",  elf.header.e_ehsize);
			printf("  Program header size:  %d\n",    elf.header.e_phentsize);
			printf("  Number of Program hdrs:  %d\n",   elf.header.e_phnum);
			printf("  Section header size:  %d\n",    elf.header.e_shentsize);
			printf("  Number of Section hdrs:  %d\n",   elf.header.e_shnum);
			printf("  Section hdr str table:  %d\n",    elf.header.e_shstrndx);
			printf("%s\n", "");
		}
		elf.shdr = elf_section_load(fp, elf.header.e_shoff, elf.header.e_shnum * sizeof(Elf32_Shdr));
		Elf32_Shdr* shdr = elf.shdr;
		if (elf.header.e_shstrndx) // таблица строк может отсутствовать
			elf.shstrtab = elf_section_load(fp, elf.shdr[elf.header.e_shstrndx].sh_offset, elf.shdr[elf.header.e_shstrndx].sh_size);
		if (elf.header.e_shoff!=0 && elf.header.e_shentsize==sizeof(Elf32_Shdr)) {// загрузить заголовки секций
			if (options.section_headers || options.all) {// отобразить таблицу секций
				printf("Section headers: # %d\n", elf.header.e_shnum);
				printf("  [No]  Name                 Type         Address   Offset  Size    ES  Flg  Ln  Inf  Al\n");
				for (unsigned int i=0; i<elf.header.e_shnum; i++){
					char flg[4];
					y_sh_flags(shdr[i].sh_flags, flg);
					printf("  [%2d]  %-20s %-12s %08x  %06x  %06x  %02x  %-3s  %2d  %3d  %2d\n",
						i, yname(elf.shstrtab+shdr[i].sh_name),
						yname(get_name(shdr[i].sh_type, NAMES(sht_names))),
						shdr[i].sh_addr, shdr[i].sh_offset, shdr[i].sh_size,
						shdr[i].sh_entsize, flg,
						shdr[i].sh_link, shdr[i].sh_info, shdr[i].sh_addralign);
				}
				printf("%s\n", "");
			}
		}
		if ((options.program_headers || options.all) && elf.header.e_phoff!=0) {// загрузить заголовки программ
			printf("Program headers: # %d\n", elf.header.e_phnum);
			printf("  Type       Offset    Virt.addr   Phys.addr   File sz  Mem.sz   Flg  Align\n");
			Elf32_Phdr* phdr= elf_section_load(fp, elf.header.e_phoff, elf.header.e_phnum * sizeof(Elf32_Phdr));
			int i;
			for (i=0; i<elf.header.e_phnum; i++){
				char flg[4];
				y_ph_flags(phdr[i].p_flags, flg);
				printf("  %-10s 0x%06x  0x%08x  0x%08x  0x%05x  0x%05x  %-3s  0x%x\n",
					yname(get_name(phdr[i].p_type, NAMES(pt_names))),
					phdr[i].p_offset, phdr[i].p_vaddr, phdr[i].p_paddr,
					phdr[i].p_filesz, phdr[i].p_memsz, flg, phdr[i].p_align);
			}
			free(phdr);
			printf("%s\n", "");
		}
		if (options.comments) {
			int idx = elf32_section_index(&elf, ".comment");
			if (idx >= 0) {
				printf("Comment: # %u\n", (unsigned)shdr[idx].sh_size);
				char* comment = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
				printf("%s\n", comment+1);
				printf("%s\n", "");
				free(comment);
			}
		}
		ElfHash_t* htable  = NULL;
		GnuHash_t* gnu_htable  = NULL;
		Elf32_Dyn* tags    = NULL;
		Elf32_Sym* symbols = NULL;
		char*	   dynstr  = NULL; 
		char*	   strings = NULL; 
		int idx = elf32_section_id(&elf, SHT_HASH, 	 ".hash");
		if (idx >= 0) {
			htable  = elf_section_load(fp, elf.shdr[idx].sh_offset, elf.shdr[idx].sh_size);
			printf("HTable: nbuckets=%d, nchain=%d\n", htable->nbucket, htable->nchain);
		}
		idx = elf32_section_id(&elf, SHT_GNU_HASH, 	 ".gnu.hash");
		if (idx >= 0) {
			gnu_htable  = elf_section_load(fp, elf.shdr[idx].sh_offset, elf.shdr[idx].sh_size);
		}
		idx = elf32_section_id(&elf, SHT_STRTAB, ".strtab");
		if (idx >= 0) {
			strings = elf_section_load(fp, elf.shdr[idx].sh_offset, elf.shdr[idx].sh_size);
		}	
		idx = elf32_section_id(&elf, SHT_STRTAB, ".dynstr");
		if (idx >= 0) {
			strings = elf_section_load(fp, elf.shdr[idx].sh_offset, elf.shdr[idx].sh_size);
		}	
		idx = elf32_section_id(&elf, SHT_DYNAMIC, ".dynamic");
		if (idx >= 0){
			tags = elf_section_load(fp, elf.shdr[idx].sh_offset, elf.shdr[idx].sh_size);
		}
		if ((options.symbols || options.all) && tags!=NULL) {
			printf("Dynamic '%s': # %d\n",
				elf.shstrtab + elf.shdr[idx].sh_name,
				(int)(shdr[idx].sh_size/sizeof(Elf32_Dyn)));
			printf("  Tag           tag_id      Name/Value\n");
			for (unsigned int i=0; i<shdr[idx].sh_size/sizeof(Elf32_Dyn); i++){
				const char* name = yname(get_name(tags[i].d_tag, NAMES(dt_names)));
				if (tags[i].d_tag==DT_NEEDED) {
					const char* libname = (const char*)(strings + tags[i].d_un.d_val);
					printf("  %-14s %-12s %s\n", name, "", libname);
				} else
					printf("  %-14s %-12d 0x%x\n", name, tags[i].d_tag, tags[i].d_un.d_val);
				if (tags[i].d_tag==DT_NULL) break;
			}
			printf("%s\n", "");
		}
		if (tags) {// построить таблицу поиска смещений по `DT_*` идентификаторам 
			for (unsigned int i=0; i<shdr[idx].sh_size/sizeof(Elf32_Dyn); i++){
				if (tags[i].d_tag < 32) {
					// dt_index[tags[i].d_tag] = i;
				}
			}
		}

		if (options.needed || options.all) {
			Elf32_Verneed* verneed = NULL;
			idx = elf32_section_id(&elf, SHT_GNU_verneed, ".gnu.version_r");
			if (idx >= 0)
				verneed = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
			if (verneed)
				y_verneed(elf.shstrtab+shdr[idx].sh_name, verneed, strings);
		}
		idx = elf32_section_id(&elf, SHT_STRTAB, ".dynstr");
		if (idx >= 0) {
			dynstr = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
		}	
		idx = elf32_section_id(&elf, SHT_STRTAB, ".strtab");
		if (idx >= 0) {
			strings = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
		}	
		idx = elf32_section_id(&elf, SHT_DYNSYM, ".dynsym");// по типу искать
		if (idx >= 0) {
			symbols = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
		} else {
		}
		Elf32_Sym* symtab = NULL;// D_PTR (map, l_info[DT_SYMTAB]);
		idx = elf32_section_id(&elf, SHT_DYNSYM, ".dynsym");// по типу искать
		if (idx >= 0) {
			symtab = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
		}
		const char* strtab = NULL;// D_PTR (map, l_info[DT_STRTAB]);
		idx = elf32_section_id(&elf, SHT_STRTAB, ".dynstr");
		if (idx >= 0) {
			strtab = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
		}	
		// отдельно строить динамическую таблицу и таблицу симвлов
		if ((options.symbols || options.all) && symbols!=NULL && strings!=NULL) {// построить таблицу символов
			printf("Symbol table '%s': # %d\n",
				elf.shstrtab + elf.shdr[idx].sh_name,
				(int)(shdr[idx].sh_size/sizeof(Elf32_Sym)));
			printf("  No  Value     Size  Type    Bind    Ndx   Name\n");
			char buf[12];
			for (unsigned int i=0; i<shdr[idx].sh_size/sizeof(Elf32_Sym); i++){
				const char* shn = get_name(symbols[i].st_shndx, NAMES(shn_names));
				if (shn==NULL) {
					sprintf(buf, "%d",symbols[i].st_shndx);
					shn = buf;
				}
				const char * name = ELF32_ST_TYPE(symbols[i].st_info)==STT_SECTION?
					elf.shstrtab+shdr[symbols[i].st_shndx].sh_name:
					strings+symbols[i].st_name;
				printf("  %-3d %08x  %-5d %-7s %-7s %-4s %s\n", i,
					symbols[i].st_value, symbols[i].st_size,
					yname(get_name(ELF32_ST_TYPE(symbols[i].st_info), NAMES(stt_names))),
					yname(get_name(ELF32_ST_BIND(symbols[i].st_info), NAMES(stb_names))),
					shn, yname(name));
				
				// проверить hash
				if (0 && symtab[i].st_name!=0 && htable!=NULL) {
					uint32_t k = elf32_hashtable_lookup(htable, name, symtab, strtab);
					if (k==STN_UNDEF) printf("hash fail.. '%s' (%d)\n", name, ELF32_ST_TYPE(symtab[i].st_info));
					else printf("hash '%s' ..ok\n", strtab+symtab[k].st_name);
				}
				if (0 && symtab[i].st_name!=0 && gnu_htable!=NULL) {
					uint32_t k = elf32_gnu_htable_lookup(gnu_htable, name, symtab, strtab);
					if (k==STN_UNDEF) printf("ghash fail.. '%s' (%d)\n", name, ELF32_ST_TYPE(symtab[i].st_info));
					else printf("ghash '%s' ..ok\n", strtab + symtab[k].st_name);
				}
			}
			printf("%s\n", "");
		}
		if ((options.relocations || options.all) && shdr!=NULL && elf.shstrtab!=NULL && symbols!=NULL)// relocate sections
		for (idx=0; idx< elf.header.e_shnum; idx++) {
			if (shdr[idx].sh_type == SHT_REL) {// для каждой секци подобного типа
				printf("Relocs '%s': # offset 0x%x, %u\n",
					elf.shstrtab+shdr[idx].sh_name,
					shdr[idx].sh_offset, (unsigned)(shdr[idx].sh_size/sizeof(Elf32_Rel)));
				printf("  Offset    Info        Type               symbol_value  symbol_type  shndx  Name\n");
				Elf32_Rel * rel = elf_section_load(fp, shdr[idx].sh_offset, shdr[idx].sh_size);
				uint8_t* segment = NULL;
				/* segment_addr — sh_addr секции. P = адрес команды.
				   +4 только Thumb JUMP19/JUMP24/PC22. ARM-состояние: +8. Абсолютные записи без сдвига PC. */
				uint32_t segment_addr = 0;
				if (_strcmp(elf.shstrtab+shdr[idx].sh_name, ".rel.dyn")==0 ){
					//section_id(SHT_PROGBITS, name+4)
				} else
				if (shdr[idx-1].sh_type == SHT_PROGBITS) {// можно найти путем section_id(SHT_PROGBITS, name+4)
					segment = elf_section_load(fp, shdr[idx-1].sh_offset, shdr[idx-1].sh_size);
					segment_addr = shdr[idx-1].sh_addr;
				}
				const Names_t* rel_names = NULL;
				size_t   rel_sz = 0;
				switch(elf.header.e_machine) {// выбор таблицы имен для платформы
				case EM_ARM:
					rel_names = rela_type_names_arm;
					rel_sz = NAMES_SIZE(rela_type_names_arm);
					break;
				case EM_386:
					rel_names = rela_type_names_i386;
					rel_sz = NAMES_SIZE(rela_type_names_i386);
					break;
				default:
					break;
				}
				for (unsigned int i=0; i< shdr[idx].sh_size/sizeof(Elf32_Rel); i++){
					int n = ELF32_R_SYM(rel[i].r_info);// идентификатор символа
					printf("  %08x  %08x  %-18s %08x      %-12s %d      %s\n",
						rel[i].r_offset, rel[i].r_info,
						yname(rel_names?get_name(rel[i].r_info & 0xFF, rel_names, rel_sz):"unknown"),
						symbols[n].st_value,
						yname(get_name(ELF32_ST_TYPE(symbols[n].st_info), NAMES(stt_names))),
						symbols[n].st_shndx,
						yname(ELF32_ST_TYPE(symbols[n].st_info)==STT_SECTION?
							elf.shstrtab+shdr[symbols[n].st_shndx].sh_name:
							strings +symbols[n].st_name));
					if (segment ) {// && symbols[i].st_shndx != SHN_UNDEF
						int n = ELF32_R_SYM(rel[i].r_info);
						uint32_t symbol_value = symbols[n].st_value;
						if (symbols[n].st_shndx < elf.header.e_shnum) {
							symbol_value += shdr[symbols[n].st_shndx].sh_addr;// адрес сегмента в котором расположен символ
						} else 
						if (symbols[n].st_shndx==SHN_UNDEF) 
							continue;
						else {
							// ABS COM
						}
						/* сдвиг PC задаёт тип релокации, не класс ELF. См. elf_arm_relocate. */
						USED(segment_addr);
						// elf_arm_relocate_fast(rel+i, symbol_value, segment, segment_addr);
					}
				}
				printf("%s\n", "");
				if (segment) free(segment);
				free(rel);
			}
		}
		
		free(elf.shstrtab);
		free(elf.shdr);
		free(symbols);
		free(dynstr);
		free(strings);
	}
	fclose(fp);
	fflush(stdout);
	return 0;
}
// Объявляем "слабый" main, который просто вызывает a_main
__weak int main(int argc, char **argv) {
    return applet_elf(argc, argv);
}
#endif
#include "r3_module.h"
MODULE("elf", applet_elf);

	//! \}
