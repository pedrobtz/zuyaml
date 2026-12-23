#define R_NO_REMAP
#include <R.h>
#include <Rinternals.h>
#include <R_ext/Rdynload.h>
#include <R_ext/Visibility.h>
#include <stdio.h>

#include "zuyaml.h"

/*
 * Report the version string compiled into the vendored cyaml sources.
 *
 * Internal, and deliberately the only native routine in M1. cyaml_internal.h
 * falls back to "0.0.0-dev" unless the build defines CYAML_VERSION_STR, which
 * upstream's CMake does and we do not use -- so src/Makevars must supply it.
 * The test in tests/testthat/test-vendor.R compares this against
 * inst/cyaml-VERSION, catching both a botched re-vendor and a dropped -D flag.
 */
static SEXP zuyaml_cyaml_version_(void)
{
    return Rf_mkString(cyaml_version());
}

/*
 * The decimal text of whole, finite doubles, for zuyaml_bigint(); NA stays
 * NA. The C library's printf, not R's sprintf() or format(): on Windows R
 * formats through its bundled trio, which works in long double, and where
 * long double is a plain double (Windows arm64) its digits go wrong from
 * about the 16th significant one, so 2^60 + 512 would not read
 * 1152921504606847488. The R side has checked that every value is whole and
 * finite, so "%.0f" is exact and at most 309 digits.
 */
static SEXP zuyaml_whole_text_(SEXP x)
{
    R_xlen_t n = XLENGTH(x);
    SEXP out = PROTECT(Rf_allocVector(STRSXP, n));
    const double* v = REAL(x);
    char buf[512];
    for (R_xlen_t i = 0; i < n; i++) {
        if (ISNAN(v[i])) {
            SET_STRING_ELT(out, i, NA_STRING);
            continue;
        }
        snprintf(buf, sizeof buf, "%.0f", v[i] == 0 ? 0.0 : v[i]);
        SET_STRING_ELT(out, i, Rf_mkChar(buf));
    }
    UNPROTECT(1);
    return out;
}

static const R_CallMethodDef call_methods[] = {
    { "zuyaml_cyaml_version_", (DL_FUNC)&zuyaml_cyaml_version_, 0 },
    { "zuyaml_whole_text_", (DL_FUNC)&zuyaml_whole_text_, 1 },
    { "zuyaml_parse_", (DL_FUNC)&zuyaml_parse_, 10 },
    { "zuyaml_emit_", (DL_FUNC)&zuyaml_emit_, 5 },
    { NULL, NULL, 0 }
};

void R_init_zuyaml(DllInfo* dll); /* R calls it by name; no header declares it */

void attribute_visible R_init_zuyaml(DllInfo* dll)
{
    R_registerRoutines(dll, NULL, call_methods, NULL, NULL);
    R_useDynamicSymbols(dll, FALSE);
    R_forceSymbols(dll, TRUE);
}
