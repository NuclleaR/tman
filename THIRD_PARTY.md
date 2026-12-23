# Third-party code

tman is licensed under GPL-3.0 (see `LICENSE`). It contains code from these projects.

## FBI

- Origin: https://github.com/Steveice10/FBI, commit `ec259153e25fc77ee999b8caadac7e73d2e5e41a`
- Licence: MIT
- Used in: files in `src/` that name FBI in their first line. The code was migrated from C to C++.

```text
Copyright (C) 2015-2019 Steveice10

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```

## buildtools

- Origin: https://github.com/Steveice10/buildtools, commit `b7043ff1854be48ef0d055bba81b0a69a5bc892f`
- Licence: MIT
- Used in: `meta/tman.rsf`, `cmake/cia.cmake`

```text
Copyright (C) 2016-2020 Steveice10

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```

## ftpd

- Origin: https://github.com/mtheall/ftpd, version 3.2.2, commit `8cd5e109fedcdc087744338ce73aea5266650a0b`
- Licence: GPL-3.0-or-later, Copyright (C) 2026 Michael Theall. Text: `third_party/ftpd/LICENSE`
- Used in: `third_party/ftpd/` (server core), `src/ftp/ftpd_platform.cpp`, `src/system/network.*`
- Changed files have a dated notice at the top. `CMakeLists.txt` was replaced.
- `third_party/ftpd/source/posix/` comes from BSD through ftpd, unmodified. Copyright and licence are at the top of each file.

## Microsoft GSL

- Origin: https://github.com/microsoft/GSL, version 4.1.0, commit `87f9d768866548b5b86e72be66c60c5abd4d9b37`, unmodified headers
- Licence: MIT, Copyright (c) 2015 Microsoft Corporation. Text: `third_party/gsl/LICENSE`
- Used in: `third_party/gsl/`, by ftpd

## quirc

- Origin: https://github.com/dlbeer/quirc, copied from FBI `source/libs/quirc` at the commit above, unmodified
- Licence: ISC
- Used in: `third_party/quirc/` (`CMakeLists.txt` was added)

```text
quirc -- QR-code recognition library
Copyright (C) 2010-2012 Daniel Beer <dlbeer@gmail.com>

Permission to use, copy, modify, and/or distribute this software for
any purpose with or without fee is hereby granted, provided that the
above copyright notice and this permission notice appear in all
copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE
AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL
DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR
PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER
TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
PERFORMANCE OF THIS SOFTWARE.
```

# Linked libraries

These libraries are not in this repository. devkitPro's packages provide them, and the built app contains them.

| Library | Version | Licence | Copyright |
|---------|---------|---------|-----------|
| [libctru](https://github.com/devkitPro/libctru) | 2.7 | zlib | The libctru contributors |
| [citro2d](https://github.com/devkitPro/citro2d) | 1.7.0 | zlib | 2017-2018 fincs |
| [citro3d](https://github.com/devkitPro/citro3d) | 1.7.1 | zlib | 2014-2018 fincs |
| [zlib](https://zlib.net) | 1.3.1 | zlib | Jean-loup Gailly and Mark Adler |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) | 2.28.8 | Apache-2.0 or GPL-2.0-or-later; tman uses it under GPL-2.0-or-later | The Mbed TLS Contributors |
| [curl](https://curl.se) | 8.4.0 | curl | 1996-2023 Daniel Stenberg and many contributors |

The runtime libraries of devkitARM are linked too: newlib, under [several permissive licences](https://sourceware.org/newlib/COPYING.NEWLIB), and GCC's libgcc and libstdc++, under GPL-3.0 with the GCC Runtime Library Exception.

## zlib licence

```text
This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.

Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

## curl licence

```text
COPYRIGHT AND PERMISSION NOTICE

Copyright (c) 1996 - 2023, Daniel Stenberg, <daniel@haxx.se>, and many
contributors, see the THANKS file.

All rights reserved.

Permission to use, copy, modify, and distribute this software for any purpose
with or without fee is hereby granted, provided that the above copyright
notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF THIRD PARTY RIGHTS. IN
NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE
OR OTHER DEALINGS IN THE SOFTWARE.

Except as contained in this notice, the name of a copyright holder shall not
be used in advertising or otherwise to promote the sale, use or other dealings
in this Software without prior written authorization of the copyright holder.
```
