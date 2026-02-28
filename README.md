# tclpoppler

A Tcl Extension (TEA) that bridges the [Poppler](https://poppler.freedesktop.org/)
C++ PDF library to the Tcl interpreter.  Provides PDF text extraction and
metadata access without shelling out to `pdftotext`.

---

## API

```tcl
package require tclpoppler

# Open a PDF — returns a document command handle
set doc [poppler::open /path/to/file.pdf]
set doc [poppler::open encrypted.pdf -password s3cr3t]

# Page count
$doc pages                      ;# → integer

# Extract text (UTF-8)
$doc text                       ;# all pages
$doc text -page 0               ;# single page, 0-indexed
$doc text -from 2 -to 5         ;# inclusive page range
$doc text -layout raw           ;# stream order (like pdftotext -raw)
$doc text -layout physical      ;# (default) column/reading-order heuristic
$doc text -layout none          ;# no layout processing

# Metadata
$doc info title
$doc info author
$doc info subject
$doc info creator
$doc info producer
$doc info keywords

# Close and free resources
$doc close
```

### Legalpad usage pattern

```tcl
# Extract full text for embedding
proc pdf_to_text {path} {
    set doc [poppler::open $path]
    set text [$doc text]
    $doc close
    return $text
}

# Extract with metadata header (matches AnythingLLM collector output)
proc pdf_to_text_with_meta {path} {
    set doc [poppler::open $path]
    set title   [$doc info title]
    set text    [$doc text]
    $doc close
    if {$title eq ""} { set title [file tail $path] }
    return "<document_metadata>\nsourceDocument: $title\n</document_metadata>\n$text"
}
```

---

## Dependencies

| Package | openSUSE / SLES | Debian / Ubuntu | Notes |
|---|---|---|---|
| Poppler C++ dev | `libpoppler-devel` | `libpoppler-cpp-dev` | provides `poppler/cpp/poppler-document.h` |
| Tcl dev | `tcl-devel` | `tcl-dev` | includes + stub library |
| C++ compiler | `gcc-c++` | `g++` | C++14 minimum |
| CMake | `cmake` | `cmake` | v3.14+ for CMake build |
| pkg-config | `pkg-config` | `pkg-config` | used by both build systems |

Install on openSUSE:
```bash
sudo zypper install libpoppler-devel tcl-devel gcc-c++ cmake pkg-config
```

Install on Debian/Ubuntu:
```bash
sudo apt install libpoppler-cpp-dev tcl-dev g++ cmake pkg-config
```

---

## Building — CMake (recommended)

```bash
cd /path/to/tclpoppler
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

The package is installed to `$(CMAKE_INSTALL_PREFIX)/lib/tclpoppler1.0/`.

To install to a non-system path (e.g. alongside ActiveTcl):
```bash
cmake -S . -B build \
      -DCMAKE_INSTALL_PREFIX=/opt/ActiveTcl-8.6 \
      -DTCL_STUB_LIBRARY=/opt/ActiveTcl-8.6/lib/libtclstub8.6.a
cmake --build build && cmake --install build
```

---

## Building — configure / make (traditional TEA)

```bash
autoreconf -i          # generates ./configure from configure.ac
./configure --prefix=/usr/local
make
sudo make install
```

If tclConfig.sh is not on a standard path (e.g. ActiveTcl):
```bash
./configure --with-tcl=/opt/ActiveTcl-8.6/lib
```

The `AX_CXX_COMPILE_STDCXX` macro is required.  Install it with:
```bash
sudo zypper install autoconf-archive   # openSUSE
sudo apt  install autoconf-archive     # Debian/Ubuntu
```

---

## Loading the package

Tcl finds the package automatically if the install directory is in
`auto_path` or `TCLLIBPATH`:

```tcl
# Add once, or set TCLLIBPATH=/usr/local/lib in the environment
lappend auto_path /usr/local/lib

package require tclpoppler
```

For development without installing:
```tcl
load ./build/tclpoppler.so Tclpoppler
```

---

## Project structure

```
tclpoppler/
  generic/
    tclpoppler.cpp      C++/Tcl bridge — all extension logic
  CMakeLists.txt        CMake build (primary)
  configure.ac          TEA autoconf build (alternative)
  Makefile.in           Makefile template (processed by ./configure)
  pkgIndex.tcl.in       Package index template
  README.md             This file
```

---

## Notes

- Pages are **0-indexed** throughout the API, matching Poppler's native convention.
- `$doc text` inserts a newline between pages when extracting multiple pages.
- The extension is **not safe** for untrusted interpreters (`SafeInit` returns an error).
- The document command is automatically cleaned up if the interpreter is deleted.
