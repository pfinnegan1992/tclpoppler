# ---------------------------------------------------------------------------
# configure.ac — traditional TEA autoconf build for tclpoppler
#
# Usage:
#   autoreconf -i          (if configure doesn't exist yet)
#   ./configure [options]
#   make && make install
#
# Options:
#   --with-tcl=DIR         directory containing tclConfig.sh
#   --prefix=DIR           install prefix  (default /usr/local)
# ---------------------------------------------------------------------------

AC_PREREQ([2.69])
AC_INIT([tclpoppler],[1.0])
AC_CONFIG_SRCDIR([generic/tclpoppler.cpp])
AC_CANONICAL_HOST

# C++ compiler
AC_PROG_CXX
AC_LANG([C++])

# Require C++14
AX_CXX_COMPILE_STDCXX([14],[noext],[mandatory])

# ---------------------------------------------------------------------------
# Tcl: locate tclConfig.sh to get include paths, stub library spec, etc.
# ---------------------------------------------------------------------------
AC_ARG_WITH([tcl],
  [AS_HELP_STRING([--with-tcl=DIR],
    [directory containing tclConfig.sh  [searches common paths]])],
  [TCL_BIN_DIR=$withval])

AC_MSG_CHECKING([for tclConfig.sh])
if test -z "$TCL_BIN_DIR"; then
  for d in \
      /opt/ActiveTcl-8.6/lib          \
      /usr/lib/tcl8.6                  \
      /usr/lib64/tcl8.6                \
      /usr/local/lib/tcl8.6            \
      /usr/lib                         \
      /usr/local/lib; do
    if test -f "$d/tclConfig.sh"; then
      TCL_BIN_DIR=$d; break
    fi
  done
fi

if test -n "$TCL_BIN_DIR" && test -f "$TCL_BIN_DIR/tclConfig.sh"; then
  . "$TCL_BIN_DIR/tclConfig.sh"
  # Evaluate deferred variables that tclConfig.sh may leave as expressions
  eval "TCL_INCLUDE_SPEC=\"$TCL_INCLUDE_SPEC\""
  eval "TCL_STUB_LIB_SPEC=\"$TCL_STUB_LIB_SPEC\""
  AC_MSG_RESULT([$TCL_BIN_DIR/tclConfig.sh])
else
  # Fall back to pkg-config
  AC_MSG_RESULT([not found, trying pkg-config])
  PKG_CHECK_MODULES([TCL],[tcl >= 8.6],[],[
    AC_MSG_ERROR([Tcl 8.6+ not found. Install tcl-devel (RPM) or tcl-dev (DEB),
      or pass --with-tcl=/path/to/tclConfig.sh/parent])])
  TCL_INCLUDE_SPEC="$TCL_CFLAGS"
  TCL_STUB_LIB_SPEC="-ltclstub8.6"
fi

AC_SUBST([TCL_INCLUDE_SPEC])
AC_SUBST([TCL_STUB_LIB_SPEC])

# ---------------------------------------------------------------------------
# Poppler C++ API
# ---------------------------------------------------------------------------
PKG_CHECK_MODULES([POPPLER],[poppler-cpp >= 0.30],[],[
  AC_MSG_ERROR([poppler-cpp >= 0.30 not found.
  Install:  zypper install libpoppler-devel   (openSUSE/SLES)
            apt   install libpoppler-cpp-dev  (Debian/Ubuntu)
            dnf   install poppler-devel       (Fedora/RHEL)])])

AC_SUBST([POPPLER_CFLAGS])
AC_SUBST([POPPLER_LIBS])

# ---------------------------------------------------------------------------
# Shared library link command and file suffix
# ---------------------------------------------------------------------------
case $host_os in
  darwin*)
    SHLIB_SUFFIX=".dylib"
    SHLIB_LD='$(CXX) -dynamiclib -undefined dynamic_lookup'
    ;;
  cygwin*|mingw*)
    SHLIB_SUFFIX=".dll"
    SHLIB_LD='$(CXX) -shared'
    ;;
  *)
    SHLIB_SUFFIX=".so"
    SHLIB_LD='$(CXX) -shared -fPIC'
    ;;
esac

AC_SUBST([SHLIB_SUFFIX])
AC_SUBST([SHLIB_LD])

# ---------------------------------------------------------------------------
# Install prefix
# ---------------------------------------------------------------------------
AC_PREFIX_DEFAULT([/usr/local])

# ---------------------------------------------------------------------------
# Output
# ---------------------------------------------------------------------------
AC_CONFIG_FILES([Makefile pkgIndex.tcl])
AC_OUTPUT

AC_MSG_NOTICE([
  tclpoppler 1.0 configured
  ─────────────────────────────────────
  CXX            : $CXX
  TCL includes   : $TCL_INCLUDE_SPEC
  TCL stub lib   : $TCL_STUB_LIB_SPEC
  Poppler CFLAGS : $POPPLER_CFLAGS
  Poppler LIBS   : $POPPLER_LIBS
  Shared lib ext : $SHLIB_SUFFIX
  Install prefix : $prefix
  ─────────────────────────────────────
  Run: make && sudo make install
])
