#ifndef __ELF_H
#define __ELF_H
#include <stdint.h>

#define ELFCLASSNONE 0
#define ELFCLASS32 1
#define ELFCLASS64 2

#define ELFDATANONE 0
#define ELFDATA2LSB 1
#define ELFDATA2MSB 2

// OS ABI identification.
enum {
  ELFOSABI_NONE = 0,           // UNIX System V ABI
  ELFOSABI_SYSV = 0,       		/* Alias.  */
  ELFOSABI_HPUX = 1,           // HP-UX operating system
  ELFOSABI_NETBSD = 2,         // NetBSD
  ELFOSABI_GNU = 3,            // GNU/Linux
  ELFOSABI_LINUX = 3,          // Historical alias for ELFOSABI_GNU.
  ELFOSABI_HURD = 4,           // GNU/Hurd
  ELFOSABI_SOLARIS = 6,        // Solaris
  ELFOSABI_AIX = 7,            // AIX
  ELFOSABI_IRIX = 8,           // IRIX
  ELFOSABI_FREEBSD = 9,        // FreeBSD
  ELFOSABI_TRU64 = 10,         // TRU64 UNIX
  ELFOSABI_MODESTO = 11,       // Novell Modesto
  ELFOSABI_OPENBSD = 12,       // OpenBSD
  ELFOSABI_OPENVMS = 13,       // OpenVMS
  ELFOSABI_NSK = 14,           // Hewlett-Packard Non-Stop Kernel
  ELFOSABI_AROS = 15,          // AROS
  ELFOSABI_FENIXOS = 16,       // FenixOS
  ELFOSABI_CLOUDABI = 17,      // Nuxi CloudABI
  ELFOSABI_CUDA = 51,          // NVIDIA CUDA architecture.
  ELFOSABI_CUDA_V2 = 41,       // NVIDIA CUDA architecture.
  ELFOSABI_ARM_AEABI  = 64,
  ELFOSABI_ARM_FDPIC  = 65,
  ELFOSABI_FIRST_ARCH = 64,    // First architecture-specific OS ABI
  ELFOSABI_AMDGPU_HSA = 64,    // AMD HSA runtime
  ELFOSABI_AMDGPU_PAL = 65,    // AMD PAL runtime
  ELFOSABI_AMDGPU_MESA3D = 66, // AMD GCN GPUs (GFX6+) for MESA runtime
  ELFOSABI_ARM = 97,           // ARM
  ELFOSABI_C6000_ELFABI = 64,  // Bare-metal TMS320C6000
  ELFOSABI_C6000_LINUX = 65,   // Linux TMS320C6000
  ELFOSABI_STANDALONE = 255,   // Standalone (embedded) application
  ELFOSABI_LAST_ARCH = 255     // Last Architecture-specific OS ABI
};

#define EM_386		3		/* Intel 80386 */

#define EM_MIPS		8		/* */
#define EM_PPC    	20      /* PowerPC */
#define EM_PPC64	21		/* 64-bit PowerPC */
#define EM_S390		22		/* IBM System/390 */
#define EM_ARM    	40      /* ARM */
#define EM_X86_64	62		/* AMD x86-64 */
#define EM_MCST_ELBRUS 175
#define EM_AARCH64 	183        /* ARM AARCH64 */
#define EM_AVR32  	185        /* Amtel 32-bit microprocessor */
#define EM_STM8   	186        /* STMicroelectronics STM8 */
#define EM_CUDA 	190
#define EM_MCHP_PIC	204        /* Microchip 8-bit PIC(r) */
#define EM_AMDGPU	224        /* AMD GPU */
#define EM_RISCV    243
#define EM_BPF		247        /* Linux BPF -- in-kernel virtual machine */
#define EM_LOONGARCH 258     // LoongArch

#define ET_NONE 	0 //!< No file type
#define ET_REL 		1 //!< Relocatable file
#define ET_EXEC 	2 //!< Executable file
#define ET_DYN 		3 //!< Shared object file
#define ET_CORE 	4 //!< Core file
#define ET_LOPROC 0xff00 //!< Processor-specific
#define ET_HIPROC 0xffff //!< Processor-specific

typedef uint32_t Elf32_Word;
typedef  int32_t Elf32_Sword;
typedef uint32_t Elf32_Addr;
typedef uint32_t Elf32_Off; //!< смещение 
typedef uint16_t Elf32_Half;

typedef uint32_t Elf64_Word;
typedef  int32_t Elf64_Sword;
typedef uint64_t Elf64_Addr;
typedef uint64_t Elf64_Off;
typedef uint16_t Elf64_Half;
typedef uint64_t Elf64_Xword;
typedef  int64_t Elf64_Sxword;

typedef struct _Elf32_Ehdr Elf32_Ehdr; 	// elf32   header
typedef struct _Elf32_Shdr Elf32_Shdr;	// section header
typedef struct _Elf32_Sym  Elf32_Sym;	// symbol
typedef struct _Elf32_Phdr Elf32_Phdr;	// program header
typedef struct _Elf32_Dyn  Elf32_Dyn;	// dynamic section
typedef struct _Elf32_Chdr Elf32_Chdr;	// compression header

typedef struct _Elf64_Ehdr Elf64_Ehdr; 	// elf64   header
typedef struct _Elf64_Shdr Elf64_Shdr;	// section header
typedef struct _Elf64_Sym  Elf64_Sym;	// symbol
typedef struct _Elf64_Phdr Elf64_Phdr;	// program header
typedef struct _Elf64_Dyn  Elf64_Dyn;	// dynamic section
typedef struct _Elf64_Chdr Elf64_Chdr;	// compression header

#define EI_NIDENT 16
struct _Elf32_Ehdr {
	unsigned char	e_ident[EI_NIDENT];
/*	struct {
		uint32_t magic;	// 0x7f 0x45 0x4c 0x46
		uint8_t class;	// 1- 32 bit, 2- 64 bit
		uint8_t data;	// 1- little endian, 2- big endian
		uint8_t version;// 1- current
		uint8_t os_abi;
		uint8_t abi_version;
		uint8_t pad[7];
	} e_ident; */
	Elf32_Half e_type;		//!< 1 - перемещаемый, 2 - исполняемый, 3 - разделяемый, 4 - ядро, 
	Elf32_Half e_machine;	//!< 40 - ARM, 62 - x86-64
	Elf32_Word e_version;	//!< 1 - current
	Elf32_Addr e_entry;		//!< точка входа
	Elf32_Off  e_phoff;		//!< смещение таблицы заголовков программы
	Elf32_Off  e_shoff;		//!< смещение таблицы заголовков секций
	Elf32_Word e_flags;
	Elf32_Half e_ehsize;	//!< размер заголовка 56 или 64
	Elf32_Half e_phentsize; //!< размер одного заголовка программы 32 или 56
	Elf32_Half e_phnum;		//!< число заголовков программы
	Elf32_Half e_shentsize;	//!< размер одного заголовка секции 40 или 64
	Elf32_Half e_shnum;		//!< число заголовков секций
	Elf32_Half e_shstrndx;	//!< индекс записи в талице заголовков, названия секций .shstrtab или 0.
};
// 64-bit ELF header. Fields are the same as for ELF32, but with different types (see above).
struct _Elf64_Ehdr {
	unsigned char e_ident[EI_NIDENT];
	Elf64_Half e_type;
	Elf64_Half e_machine;
	Elf64_Word e_version;
	Elf64_Addr e_entry;
	Elf64_Off  e_phoff;
	Elf64_Off  e_shoff;
	Elf64_Word e_flags;
	Elf64_Half e_ehsize;
	Elf64_Half e_phentsize;
	Elf64_Half e_phnum;
	Elf64_Half e_shentsize;
	Elf64_Half e_shnum;
	Elf64_Half e_shstrndx;
};
/*! Таблица заголовков разделов .shsymtab */
struct _Elf32_Shdr {
	Elf32_Word sh_name;
	Elf32_Word sh_type;
	Elf32_Word sh_flags;
	Elf32_Addr sh_addr;
	Elf32_Off  sh_offset;
	Elf32_Word sh_size;
	Elf32_Word sh_link;
	Elf32_Word sh_info;
	Elf32_Word sh_addralign;
	Elf32_Word sh_entsize;
};
// Section header for ELF64 - same fields as ELF32, different types.
struct _Elf64_Shdr {
	Elf64_Word  sh_name;
	Elf64_Word  sh_type;
	Elf64_Xword sh_flags;
	Elf64_Addr  sh_addr;
	Elf64_Off   sh_offset;
	Elf64_Xword sh_size;
	Elf64_Word  sh_link;
	Elf64_Word  sh_info;
	Elf64_Xword sh_addralign;
	Elf64_Xword sh_entsize;
};
/*! Таблица символов .symtab */
struct _Elf32_Sym {
	Elf32_Word st_name;
	Elf32_Addr st_value;
	Elf32_Word st_size;
	unsigned char st_info;
	unsigned char st_other;
	Elf32_Half st_shndx;
};
// Symbol table entries for ELF64.
struct _Elf64_Sym {
  Elf64_Word st_name;     // Symbol name (index into string table)
  unsigned char st_info;  // Symbol's type and binding attributes
  unsigned char st_other; // Must be zero; reserved
  Elf64_Half st_shndx;    // Which section (header tbl index) it's defined in
  Elf64_Addr st_value;    // Value or address associated with the symbol
  Elf64_Xword st_size;    // Size of the symbol
};
/*! Таблица перемещений .rel */
typedef struct _Elf32_Rel Elf32_Rel;
struct _Elf32_Rel {
	Elf32_Addr r_offset;
	Elf32_Word r_info;
};
/*! Таблица перемещений .rela 
Elf32_Rela entries contain an explicit addend. Entries of type 
Elf32_Rel store an implicit addend in the location to be modified
*/
typedef struct _Elf32_Rela Elf32_Rela;
struct _Elf32_Rela {
	Elf32_Addr r_offset;
	Elf32_Word r_info;
	Elf32_Sword r_addend;//!<  constant addend
};
// Relocation entry, without explicit addend.
typedef struct _Elf64_Rel Elf64_Rel;
struct _Elf64_Rel {
  Elf64_Addr r_offset; // Location (file byte offset, or program virtual addr).
  Elf64_Xword r_info;  // Symbol table index and type of relocation to apply.
};
// Relocation entry with explicit addend.
typedef struct _Elf64_Rela Elf64_Rela;
struct _Elf64_Rela {
  Elf64_Addr r_offset; // Location (file byte offset, or program virtual addr).
  Elf64_Xword r_info;  // Symbol table index and type of relocation to apply.
  Elf64_Sxword r_addend; // Compute value for relocatable field by adding this.
};
// Relocation entry without explicit addend or info (relative relocations only).
typedef Elf32_Word  Elf32_Relr; // offset/bitmap for relative relocations
typedef Elf64_Xword Elf64_Relr;
/*! Таблица программ */
struct _Elf32_Phdr {
	Elf32_Word p_type;
	Elf32_Off  p_offset;
	Elf32_Addr p_vaddr;
	Elf32_Addr p_paddr;
	Elf32_Word p_filesz;
	Elf32_Word p_memsz;
	Elf32_Word p_flags;
	Elf32_Word p_align;
};
// Program header for ELF64.
struct _Elf64_Phdr {
  Elf64_Word p_type;    // Type of segment
  Elf64_Word p_flags;   // Segment flags
  Elf64_Off  p_offset;  // File offset where segment is located, in bytes
  Elf64_Addr p_vaddr;   // Virtual address of beginning of segment
  Elf64_Addr p_paddr;   // Physical addr of beginning of segment (OS-specific)
  Elf64_Xword p_filesz; // Num. of bytes in file image of segment (may be zero)
  Elf64_Xword p_memsz;  // Num. of bytes in mem image of segment (may be zero)
  Elf64_Xword p_align;  // Segment alignment constraint
};

/*! Таблица динамических параметров */
struct _Elf32_Dyn {
	Elf32_Sword d_tag;    // Type of dynamic table entry.
	union {
		Elf32_Word d_val; // Integer value of entry.
		Elf32_Addr d_ptr; // Pointer value of entry.
	} d_un;
};
// Dynamic table entry for ELF64.
struct _Elf64_Dyn {
  Elf64_Sxword d_tag;  // Type of dynamic table entry.
  union {
    Elf64_Xword d_val; // Integer value of entry.
    Elf64_Addr d_ptr;  // Pointer value of entry.
  } d_un;
};
struct _Elf32_Chdr {
  Elf32_Word        ch_type;        /* Compression format.  */
  Elf32_Word        ch_size;        /* Uncompressed data size.  */
  Elf32_Word        ch_addralign; 	/* Uncompressed data alignment.  */
};
// Compressed section header for ELF64.
struct _Elf64_Chdr {
  Elf64_Word ch_type;
  Elf64_Word ch_reserved;
  Elf64_Xword ch_size;
  Elf64_Xword ch_addralign;
};
// Note header for ELF32.
typedef struct _Elf32_Nhdr Elf32_Nhdr;
struct _Elf32_Nhdr {
  Elf32_Word n_namesz;
  Elf32_Word n_descsz;
  Elf32_Word n_type;
};
// Note header for ELF64.
typedef struct _Elf64_Nhdr Elf64_Nhdr;
struct _Elf64_Nhdr {
  Elf64_Word n_namesz;
  Elf64_Word n_descsz;
  Elf64_Word n_type;
};
// GNU version
typedef struct _Elf64_Verneed Elf32_Verneed;
typedef struct _Elf64_Verneed Elf64_Verneed;
struct _Elf64_Verneed {
    Elf64_Half    vn_version;  // Обычно 1
    Elf64_Half    vn_cnt;      // Количество Vernaux для этой библиотеки
    Elf64_Word    vn_file;     // Offset в .dynstr → имя библиотеки (например, "libc.so.6")
    Elf64_Word    vn_aux;      // Offset от начала Verneed до первого Vernaux
    Elf64_Word    vn_next;     // Offset до следующего Verneed (0 = конец)
};
typedef struct _Elf64_Vernaux Elf32_Vernaux;
typedef struct _Elf64_Vernaux Elf64_Vernaux;
struct _Elf64_Vernaux {
    Elf64_Word    vna_hash;    // Hash имени версии (SysV hash)
    Elf64_Half    vna_flags;   // Обычно 0
    Elf64_Half    vna_other;   // Индекс версии (используется в .gnu.version)
    Elf64_Word    vna_name;    // Offset в .dynstr → имя версии (например, "GLIBC_2.34")
    Elf64_Word    vna_next;    // Offset до следующего Vernaux
};

#define ELFCOMPRESS_ZLIB 1	// ZLIB/DEFLATE algorithm.
#define ELFCOMPRESS_ZSTD 2  // Zstandard algorithm

#define ELF32_ST_BIND(i) ((i)>>4)
#define STB_LOCAL 0
#define STB_GLOBAL 1
#define STB_WEAK 2
#define STB_LOPROC 13
#define STB_HIPROC 15

#define ELF32_ST_TYPE(i) ((i)&0xF)
#define STT_NOTYPE 0
#define STT_OBJECT 1
#define STT_FUNC 2
#define STT_SECTION 3
#define STT_FILE 4
#define STT_COMMON      5
#define STT_LOPROC 13
#define STT_HIPROC 15

/* Additional symbol types for Thumb.  */
#define STT_ARM_TFUNC                STT_LOPROC /* A Thumb function.  */
#define STT_ARM_16BIT                STT_HIPROC /* A Thumb label.  */
/* ARM-specific program header flags */
#define PF_ARM_SB 	0x10000000 /* Segment contains the location addressed by the static base. */
#define PF_ARM_PI   0x20000000 /* Position-independent segment.  */
#define PF_ARM_ABS  0x40000000 /* Absolute segment.  */


/*
Обозначения флагов:
  W (запись), A (назнач), X (исполняемый), M (слияние), S (строки),
  I (инфо), L (порядок ссылок), O (требуется дополнительная работа ОС),
  G (группа), T (TLS), C (сжат), x (неизвестно), o (специфич. для ОС), 
  E (исключён), y (чистый код), p (processor specific)
*/
#define SHF_WRITE 		0x01 /* Writable */
#define SHF_ALLOC 		0x02 /* Occupies memory during execution */
#define SHF_EXECINSTR 	0x04 /* Executable */
#define SHF_MERGE		0x10 /* Might be merged */
#define SHF_STRINGS		0x20 /* Contains nul-terminated strings */
#define SHF_INFO_LINK 	0x40 /* 'sh_info' contains SHT index */
#define SHF_LINK_ORDER 	0x80 /* Preserve order after combining */
#define SHF_OS_NONCONFORMING	0x100 /* Non-standard OS specific handling required */
#define SHF_GROUP		0x200 /* Section is member of a group.  */
#define SHF_TLS			0x400 /* Section hold thread-local data.  */
#define SHF_COMPRESSED	0x800 /* Section with compressed data. */
#define SHF_GNU_RETAIN  0x200000
#define SHF_MASKOS 		0x0FF00000 /* OS-specific.  */
#define SHF_MASKPROC 	0xF0000000 /* Processor-specific */
#define SHF_ORDERED 	0x40000000
#define SHF_EXCLUDE 	0x80000000

#define SHF_ARM_PURECODE 0x20000000	// The contents of this section contains only program instructions and no program data

#define ELF32_ST_INFO(b,t) (((b)<<4)+((t)&0xF))

#define ELF32_R_SYM(i) 		((i)>>8)
#define ELF32_R_TYPE(i) 	((unsigned char)(i))
#define ELF32_R_INFO(s,t) 	(((s)<<8)+(unsigned char)(t))
#define ELF64_R_SYM(i)   	((i) >> 32)
#define ELF64_R_TYPE(i)  	((i) & 0xffffffff)
#define ELF64_R_INFO(s,t) 	(((s)<<32)+(unsigned char)(t))

#define SHN_UNDEF 	0
#define SHN_ABS 	0xFFF1
#define SHN_COMMON 	0xFFF2

#define PF_R 4
#define PF_W 2
#define PF_X 1

#define PT_NULL 	0
#define PT_LOAD 	1
#define PT_DYNAMIC 	2
#define PT_INTERP  	3
#define PT_NOTE    	4
#define PT_SHLIB   	5
#define PT_PHDR    	6// PT_SHDR
#define PT_TLS      7               /* Thread local storage segment */
#define PT_GNU_EH_FRAME 0x6474e550
#define PT_GNU_STACK  	0x6474e551   // Indicates stack executability.
#define PT_GNU_RELRO 	0x6474e552	 // Read-only after relocation.
#define PT_GNU_PROPERTY 0x6474e553	 // .note.gnu.property notes sections.
#define PT_GNU_SFRAME 	0x6474e554   // GNU SFrame stack trace format.
#define PT_ARM_ARCHEXT 	0x70000000
#define PT_ARM_EXIDX 	0x70000001

#define DT_NULL         0
#define DT_NEEDED       1
#define DT_PLTRELSZ     2
#define DT_PLTGOT       3
#define DT_HASH         4
#define DT_STRTAB       5
#define DT_SYMTAB       6
#define DT_RELA         7
#define DT_RELASZ       8
#define DT_RELAENT      9
#define DT_STRSZ        10
#define DT_SYMENT       11
#define DT_INIT         12
#define DT_FINI         13
#define DT_SONAME       14
#define DT_RPATH        15
#define DT_SYMBOLIC     16
#define DT_REL          17
#define DT_RELSZ        18
#define DT_RELENT       19
#define DT_PLTREL       20
#define DT_DEBUG        21
#define DT_TEXTREL      22
#define DT_JMPREL       23
#define DT_BIND_NOW     24
#define DT_INIT_ARRAY   25
#define DT_FINI_ARRAY   26
#define DT_INIT_ARRAYSZ 27
#define DT_FINI_ARRAYSZ 28
#define DT_RUNPATH      29
#define DT_FLAGS        30
#define DT_ENCODING     32
#define DT_PREINIT_ARRAY 32
#define DT_PREINIT_ARRAYSZ 33
#define DT_NUM          34
#define DT_GNU_HASH 	0x6FFFFEF5
#define DT_VERSYM       0x6ffffff0
#define DT_RELACOUNT    0x6ffffff9
#define DT_RELCOUNT     0x6ffffffa
#define DT_FLAGS_1      0x6ffffffb
#define DT_VERDEF       0x6ffffffc
#define DT_VERDEFNUM    0x6ffffffd
#define DT_VERNEED      0x6ffffffe
#define DT_VERNEEDNUM   0x6fffffff


// Section Types, sh_type
#define SHT_NULL		0
#define SHT_PROGBITS	1
#define SHT_SYMTAB		2
#define SHT_STRTAB		3
#define SHT_RELA		4
#define SHT_HASH		5
#define SHT_DYNAMIC		6
#define SHT_NOTE		7
#define SHT_NOBITS		8
#define SHT_REL			9
#define SHT_SHLIB		10
#define SHT_DYNSYM		11
#define SHT_NUM			12
#define SHT_INIT_ARRAY	14
#define SHT_FINI_ARRAY	15
#define SHT_PREINIT_ARRAY	16
#define SHT_GROUP			17
#define SHT_SYMTAB_SHNDX	18
#define SHT_RELR 			19                        // Relocation entries; only offsets.
#define SHT_LOOS 			0x60000000                // Lowest operating system-specific type.
   // Android packed relocation section types.
   // https://android.googlesource.com/platform/bionic/+/6f12bfece5dcc01325e0abba56a46b1bcf991c69/tools/relocation_packer/src/elf_file.cc#37
#define SHT_ANDROID_REL		0x60000001
#define SHT_ANDROID_RELA	0x60000002
#define SHT_LLVM_ODRTAB		0x6fff4c00         // LLVM ODR table.
#define SHT_LLVM_LINKER_OPTIONS		0x6fff4c01 // LLVM Linker Options.
#define SHT_LLVM_CALL_GRAPH_PROFILE	0x6fff4c02 // LLVM Call Graph Profile.
#define SHT_LLVM_ADDRSIG 	0x6fff4c03         // List of address-significant symbols
#define SHT_LLVM_DEPENDENT_LIBRARIES	0x6fff4c04 // LLVM Dependent Library Specifiers.
#define SHT_LLVM_SYMPART	0x6fff4c05      // Symbol partition specification.
#define SHT_LLVM_PART_EHDR	0x6fff4c06      // ELF header for loadable partition.
#define SHT_LLVM_PART_PHDR	0x6fff4c07      // Phdrs for loadable partition.
   // Android's experimental support for SHT_RELR sections.
#define SHT_GNU_SFRAME 		0x6ffffff4      // GNU SFrame stack trace format.
#define SHT_GNU_ATTRIBUTES 	0x6ffffff5      // Object attributes.
#define SHT_GNU_HASH 		0x6ffffff6    	// GNU-style hash table.
#define SHT_GNU_LIBLIST   	0x6ffffff7
#define SHT_GNU_verdef 		0x6ffffffd      // GNU version definitions.
#define SHT_GNU_verneed 	0x6ffffffe      // GNU version references.
#define SHT_GNU_versym 		0x6fffffff      // GNU symbol versions table.
#define SHT_HIOS 			0x6fffffff      // Highest operating system-specific type.

#define SHT_LOPROC				0x70000000
#define SHT_ARM_EXIDX    		0x70000001 // Exception Index table 
#define SHT_ARM_PREEMPTMAP  	0x70000002 // BPABI DLL dynamic linking pre-emption map
#define SHT_ARM_ATTRIBUTES 		0x70000003 // ARM: Object file compatibility attributes
#define SHT_ARM_DEBUGOVERLAY 	0x70000004
#define SHT_ARM_OVERLAYSECTION 	0x70000005
#define SHT_HIPROC				0x7FFFFFFF
/*! Спецификация типов перемещений для ARM 
	\see https://github.com/ARM-software/abi-aa
 */
enum {
	R_ARM_NONE			=0,
	R_ARM_ABS32			=2,
	R_ARM_REL32			=3,
	R_ARM_THM_PC22		=10,// R_ARM_THM_PC22	
	R_ARM_THM_CALL		=10,// R_ARM_THM_PC22	
// Dynamic relocations
	R_ARM_COPY			=20,
	R_ARM_GLOB_DAT		=21,/* Create GOT entry */
	R_ARM_JUMP_SLOT		=22,/* Create PLT entry */
	R_ARM_RELATIVE		=23,/* Adjust by program base */
// Position Relative
	R_ARM_GOTOFF32		=24,/* 32 bit offset to GOT */
	R_ARM_BASE_PREL		=25,/* R_ARM_GOTPC 32 bit PC relative offset to GOT */
	R_ARM_GOT_BREL		=26,/* R_ARM_GOT32 32 bit GOT entry */

	R_ARM_THM_JUMP24	=30,
	R_ARM_BASE_ABS		=31,
	R_ARM_TARGET1		=38,
	R_ARM_PREL31		=42,
	R_ARM_THM_MOVW_ABS_NC=47,
	R_ARM_THM_MOVT_ABS	=48,

	R_ARM_THM_MOVW_PREL_NC =49,
	R_ARM_THM_MOVT_PREL	=50,

	R_ARM_THM_JUMP19	=51,
	R_ARM_THM_MOVW_BREL_NC = 87,
	R_ARM_THM_MOVT_BREL = 88,
	R_ARM_THM_MOVW_BREL = 89,
};
// в нативных приложениях (ld) используются определения:
/* We use this macro to refer to ELF types independent of the native wordsize.
   `ElfW(TYPE)' is used in place of `Elf32_TYPE' or `Elf64_TYPE'.  */
#ifndef __ELF_NATIVE_CLASS
# if defined(__x86_64__) || defined(__aarch64__)
#  define __ELF_NATIVE_CLASS 64
# else
#  define __ELF_NATIVE_CLASS 32
# endif
#endif
#if __ELF_NATIVE_CLASS == 64
# define ELF_R_SYM  ELF64_R_SYM
# define ELF_R_TYPE ELF64_R_TYPE
# define ELF_R_INFO ELF64_R_INFO
#else
# define ELF_R_SYM  ELF32_R_SYM
# define ELF_R_TYPE ELF32_R_TYPE
# define ELF_R_INFO ELF32_R_INFO
#endif
#define ElfW(type)	_ElfW (Elf, __ELF_NATIVE_CLASS, type)
#define _ElfW(e,w,t)	_ElfW_1 (e, w, _##t)
#define _ElfW_1(e,w,t)	e##w##t

#endif // __ELF_H