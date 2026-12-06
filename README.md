# R3 lib -- portable replacement Glib

Основная особенность - неблокирующие вызовы (lock-free and wait free) и возможность сборки под [CMSIS-RTOS](#), [Msys2](https://msys2.org), и Linux. Не использует сторонние библиотеки. 

Облегченная portable версия библиотеки поддерживает объекты Glib:
* `GQuark`  -- сопоставление уникальных строк и идентификаторов
* `GSList`  -- односвязные динамические списки
* `GSlice`  -- выделение памяти из массива, wait-free
* `GString` -- динамические строки
* `GData`   -- ассоциативные массивы
* `GHashTable`   -- хеш таблицы
* `GTree`   -- деревья и `GTreeNode`
* `GLog`    -- система сбора сообщений, интегрирована с MCP сервером
* `GOption` -- система построения справки, интегрирована с MCP сервером
* Утилиты `g_file_*`, `g_utf8_*`, `g_ascii_*`

R3 Уровень абстракции от операционной системы:
* C11 thread API - оболочка для управления потоками
* атомарные операции, не блокирующие mutex
* асинхронные очереди lock-free, wait-free

Стандартизованные встраиваемые компоненты безопасности
* `rsa` - цифровая подпись RSA
* `aes` - алгоритмы шифрования AES
* `hmac` -- система регистрации Message Digest алгоритмов, HMAC, PBKDF2
* `sha256`   -- хеш функции SHA2
* `shake256` -- хеш функции SHA3
* `xxh64`      -- не криптографический алгоритм хеша
* `mwc64/128`  -- не криптографический алгоритм хеша и генератор ГПСЧ
* `СRC-5/16`   -- компактная реализация алгоритмов CRC для embedded приложений
* `CRC-32/64`  -- векторная  реализация алгоритмов CRC
* `siphash` -- в сборке, балласт: без AVX и NEON, вызова из пакетов пока нет

Linux portable:
* `gpio-v2`  -- поддержка интерфейса Linux GPIO v2 управления портами I/O
* `cnt-gpio` -- счетчики частот на основе  GPIO v2
* `i2c-gpio` -- программная реализация I2C на GPIO v2

Дополнительные компоненты
* `Json`   -- основана на использовании GQuark - сопоставление ключей по идентификаторам
* `Json Schema` -- компиляция и проверка схемы документа
* `Regex`  -- собственная реализация шаблонов. 
* `Base64` -- кодирование бинарных данных 
* `MCP`    -- embedded MCP stdio сервис, GOptions/GOptionGroup/GLog

```sh
libr3
├── core          — quark, list, slice, string, tree, log, option, threads
├── linux         — gpio-v2, cnt-gpio, i2c-gpio
├── formats       — json, yaml, cbor, regex, base64, der
└── crypto
    ├── common    — rsa, aes, sha, hmac, crc, prng
    ├── gost      — magma, kuznyechik, crisp (опционально)
    └── pq        — ml_kem
```

## Сборка

Восемь целей. Столбцы — libc. Строки — компилятор. Каждая сборка пишет `build/<libc>-<arch>/libr3.a` и `libr3.so`. Объектные файлы — `.obj/<libc>-<arch>/`. Разные компиляторы не смешиваются.

Стоковые кроссы — GCC 15.2.0, пакет Ubuntu `15.2.0-16ubuntu1`. Четыре musl с musl.cc — GCC 11.2.1, дата сборки 20211120.

|  | gnu libc, GCC 15.2.0 | musl libc, GCC 11.2.1 |
|---|---|---|
| arm | `armhf`. `deflate.c` собрался. Сборка встала: `ioctl` в `r3_runtime.c` — у нас `int`, у glibc armhf `unsigned long` | `armv7`. Собрано: `build/musl-armv7/libr3.so`, 242300 байт |
| aarch64 | Собрано: `build/gnu-aarch64/libr3.so`, 334736 байт | Собрано: `build/musl-aarch64/libr3.so`, 293472 байта |
| x86_64 | Собрано: `build/gnu-x86_64/libr3.so`, 356040 байт. В списке теперь и `elf.c` | Сборка встала: `sha256_ni.c` и `ml_kem.c`, вектор `int` против `__vector` |
| riscv64 | Сборка встала: `MULH`/`SQR` в `mpz.c`, `shake256.c` тянет `x86intrin.h` | Сборка встала: `shake256.c` тянет `x86intrin.h` |

Стоковые кроссы, gnu libc:

```sh
apt install gcc-arm-linux-gnueabihf gcc-aarch64-linux-gnu gcc-riscv64-linux-gnu
```

`x86_64` берёт системный `gcc`. На этой машине `uname -o` даёт `GNU/Linux`, и в флаги входят `-D_GNU_SOURCE`, `-U_FORTIFY_SOURCE`, `-fno-stack-protector`, `-D_BITS_STDIO_H`. Для gnu libc это и есть ветка makefile.

Кроссы musl ставятся архивом с [musl.cc](https://musl.cc), каталог `/opt`:

```sh
mkdir -p /opt/x-armv7 /opt/x-aarch64 /opt/x-x86_64 /opt/x-riscv64
# уже стоят: /opt/x-armv7/armv7l-linux-musleabihf-cross
#            /opt/x-aarch64/aarch64-linux-musl-cross
wget -O /tmp/x86_64-linux-musl-cross.tgz https://musl.cc/x86_64-linux-musl-cross.tgz
wget -O /tmp/riscv64-linux-musl-cross.tgz https://musl.cc/riscv64-linux-musl-cross.tgz
tar -C /opt/x-x86_64 -xzf /tmp/x86_64-linux-musl-cross.tgz
tar -C /opt/x-riscv64 -xzf /tmp/riscv64-linux-musl-cross.tgz
```

Для musl в `make` передаётся `UNAME=Linux`. Это пустая ветка `e9pro`/`Makefile`: четыре флага gnu libc не попадают в сборку.

```sh
# gnu libc
make -C /home/george/R3-lib LIBC=gnu ARCH=armhf   CROSS_COMPILE=arm-linux-gnueabihf- -j$(nproc)
make -C /home/george/R3-lib LIBC=gnu ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu- -j$(nproc)
make -C /home/george/R3-lib LIBC=gnu ARCH=x86_64 -j$(nproc)
make -C /home/george/R3-lib LIBC=gnu ARCH=riscv64 CROSS_COMPILE=riscv64-linux-gnu- -j$(nproc)

# musl
export PATH=/opt/x-armv7/armv7l-linux-musleabihf-cross/bin:/opt/x-aarch64/aarch64-linux-musl-cross/bin:/opt/x-x86_64/x86_64-linux-musl-cross/bin:/opt/x-riscv64/riscv64-linux-musl-cross/bin:$PATH
make -C /home/george/R3-lib LIBC=musl ARCH=armv7   UNAME=Linux CROSS_COMPILE=armv7l-linux-musleabihf- -j$(nproc)
make -C /home/george/R3-lib LIBC=musl ARCH=aarch64 UNAME=Linux CROSS_COMPILE=aarch64-linux-musl- -j$(nproc)
make -C /home/george/R3-lib LIBC=musl ARCH=x86_64  UNAME=Linux CROSS_COMPILE=x86_64-linux-musl- -j$(nproc)
make -C /home/george/R3-lib LIBC=musl ARCH=riscv64 UNAME=Linux CROSS_COMPILE=riscv64-linux-musl- -j$(nproc)
```

`ARCH=armhf` и `ARCH=armv7` задают один и тот же `-march=armv7-a -mfpu=neon -mfloat-abi=hard`. Имя разное, потому что тулчейн разный: Debian `armhf` и musl `armv7l`.

## Ведение

Канон лаборатории: [`docs/канон.md`](docs/канон.md). Новый код сначала у потребителя. В `glib.h` и `LIB_SRC` — после счётчика вызовов, теста и слова [[george]].

## Лицензия и использование


Код ориентирован на встраиваемые и индустриальные системы (в т.ч. управление
контроллерами, защищённый обмен, раздача конфигураций и взаимодействие с ИИ).
Национальные алгоритмы ГОСТ и CRISP следуют рекомендациям ГОСТ / Р 1323565.* для встроенных систем.
