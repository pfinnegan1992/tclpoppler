/*
 * tclpoppler.cpp — Tcl/C++ extension bridging the Poppler PDF library
 *
 * Exposes the Poppler C++ API as a single namespace with one entry command:
 *
 *   poppler::open <path> ?-password <pw>?
 *       Open a PDF and return a document command handle (e.g. ::poppler::doc1).
 *
 * Document handle sub-commands:
 *
 *   $doc pages
 *       Return the integer page count.
 *
 *   $doc text ?-page N? ?-from N? ?-to N? ?-layout physical|raw|none?
 *       Return UTF-8 text.  Without options extracts all pages.
 *       -page N           single page (0-indexed)
 *       -from N -to M     inclusive page range (0-indexed)
 *       -layout <mode>    physical  (default, respects columns/order)
 *                         raw       (stream order, like pdftotext -raw)
 *                         none      (no layout heuristics)
 *
 *   $doc info <key>
 *       Return a metadata string (empty if not set in the PDF).
 *       Keys: title  author  subject  creator  producer  keywords
 *
 *   $doc close
 *       Destroy the handle and release all Poppler resources.
 *
 * Build:  see CMakeLists.txt or configure.ac + Makefile.in
 * Load:   package require tclpoppler
 */

#ifdef _MSC_VER
#  define WIN32_LEAN_AND_MEAN
#endif

#include <tcl.h>
#include <poppler/cpp/poppler-document.h>
#include <poppler/cpp/poppler-page.h>

#include <cstring>
#include <string>
#include <vector>

#ifndef DLLEXPORT
#  ifdef _WIN32
#    define DLLEXPORT __declspec(dllexport)
#  else
#    define DLLEXPORT
#  endif
#endif

/* ===================================================================
 * Helpers
 * =================================================================== */

static std::string
ustr_to_utf8(const poppler::ustring &us)
{
    std::vector<char> buf = us.to_utf8();
    return std::string(buf.begin(), buf.end());
}

/* ===================================================================
 * Per-document state
 * =================================================================== */

struct DocState {
    poppler::document *doc;
};

/* ===================================================================
 * DocDelProc — called when the document command is deleted.
 *              Frees the Poppler document and the DocState struct.
 * =================================================================== */

static void
DocDelProc(ClientData cd)
{
    DocState *ds = static_cast<DocState *>(cd);
    delete ds->doc;
    delete ds;
}

/* ===================================================================
 * DocObjCmd — dispatcher for $doc subcommands
 * =================================================================== */

static int
DocObjCmd(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    DocState              *ds  = static_cast<DocState *>(cd);
    poppler::document     *doc = ds->doc;

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "subcommand ?arg ...?");
        return TCL_ERROR;
    }

    const char *sub = Tcl_GetString(objv[1]);

    /* ---- pages --------------------------------------------------- */
    if (strcmp(sub, "pages") == 0) {
        if (objc != 2) {
            Tcl_WrongNumArgs(interp, 2, objv, "");
            return TCL_ERROR;
        }
        Tcl_SetObjResult(interp, Tcl_NewIntObj(doc->pages()));
        return TCL_OK;
    }

    /* ---- text ---------------------------------------------------- */
    if (strcmp(sub, "text") == 0) {
        int  nPages = doc->pages();
        int  fromPg = 0;
        int  toPg   = nPages - 1;
        bool single = false;
        poppler::page::text_layout_enum layout = poppler::page::physical_layout;

        /* Parse options */
        for (int i = 2; i < objc; ) {
            const char *opt = Tcl_GetString(objv[i]);

            if (strcmp(opt, "-page") == 0) {
                if (i + 1 >= objc) {
                    Tcl_SetResult(interp,
                        const_cast<char *>("-page requires a value"), TCL_STATIC);
                    return TCL_ERROR;
                }
                if (Tcl_GetIntFromObj(interp, objv[i+1], &fromPg) != TCL_OK)
                    return TCL_ERROR;
                toPg   = fromPg;
                single = true;
                i += 2;

            } else if (strcmp(opt, "-from") == 0) {
                if (i + 1 >= objc) {
                    Tcl_SetResult(interp,
                        const_cast<char *>("-from requires a value"), TCL_STATIC);
                    return TCL_ERROR;
                }
                if (Tcl_GetIntFromObj(interp, objv[i+1], &fromPg) != TCL_OK)
                    return TCL_ERROR;
                i += 2;

            } else if (strcmp(opt, "-to") == 0) {
                if (i + 1 >= objc) {
                    Tcl_SetResult(interp,
                        const_cast<char *>("-to requires a value"), TCL_STATIC);
                    return TCL_ERROR;
                }
                if (Tcl_GetIntFromObj(interp, objv[i+1], &toPg) != TCL_OK)
                    return TCL_ERROR;
                i += 2;

            } else if (strcmp(opt, "-layout") == 0) {
                if (i + 1 >= objc) {
                    Tcl_SetResult(interp,
                        const_cast<char *>("-layout requires a value"), TCL_STATIC);
                    return TCL_ERROR;
                }
                const char *lv = Tcl_GetString(objv[i+1]);
                if (strcmp(lv, "physical") == 0) {
                    layout = poppler::page::physical_layout;
                } else if (strcmp(lv, "raw") == 0) {
                    layout = poppler::page::raw_order_layout;
                } else if (strcmp(lv, "none") == 0) {
                    layout = poppler::page::non_raw_non_physical_layout;
                } else {
                    Tcl_SetObjResult(interp, Tcl_ObjPrintf(
                        "bad -layout \"%s\": must be physical, raw, or none", lv));
                    return TCL_ERROR;
                }
                i += 2;

            } else {
                Tcl_SetObjResult(interp, Tcl_ObjPrintf(
                    "bad option \"%s\": must be -page, -from, -to, or -layout", opt));
                return TCL_ERROR;
            }
        }

        /* Validate range */
        if (nPages == 0) {
            Tcl_SetObjResult(interp, Tcl_NewStringObj("", 0));
            return TCL_OK;
        }
        if (fromPg < 0 || toPg >= nPages || fromPg > toPg) {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf(
                "page range %d-%d out of bounds (document has %d pages, 0-indexed)",
                fromPg, toPg, nPages));
            return TCL_ERROR;
        }

        /* Accumulate text */
        std::string result;
        result.reserve(8192);

        for (int p = fromPg; p <= toPg; ++p) {
            poppler::page *pg = doc->create_page(p);
            if (!pg) continue;

            std::string pageText = ustr_to_utf8(pg->text(poppler::rectf(), layout));
            delete pg;

            if (pageText.empty()) continue;

            result += pageText;

            /* When extracting multiple pages, ensure a page break newline */
            if (!single && p < toPg && !result.empty() && result.back() != '\n')
                result += '\n';
        }

        Tcl_SetObjResult(interp,
            Tcl_NewStringObj(result.data(), static_cast<int>(result.size())));
        return TCL_OK;
    }

    /* ---- info ---------------------------------------------------- */
    if (strcmp(sub, "info") == 0) {
        if (objc != 3) {
            Tcl_WrongNumArgs(interp, 2, objv,
                "key (title|author|subject|creator|producer|keywords)");
            return TCL_ERROR;
        }
        const char *key = Tcl_GetString(objv[2]);
        std::string val;

        if      (strcmp(key, "title")    == 0) val = ustr_to_utf8(doc->get_title());
        else if (strcmp(key, "author")   == 0) val = ustr_to_utf8(doc->get_author());
        else if (strcmp(key, "subject")  == 0) val = ustr_to_utf8(doc->get_subject());
        else if (strcmp(key, "creator")  == 0) val = ustr_to_utf8(doc->get_creator());
        else if (strcmp(key, "producer") == 0) val = ustr_to_utf8(doc->get_producer());
        else if (strcmp(key, "keywords") == 0) val = ustr_to_utf8(doc->get_keywords());
        else {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf(
                "unknown key \"%s\": must be title, author, subject, "
                "creator, producer, or keywords", key));
            return TCL_ERROR;
        }

        Tcl_SetObjResult(interp,
            Tcl_NewStringObj(val.data(), static_cast<int>(val.size())));
        return TCL_OK;
    }

    /* ---- close --------------------------------------------------- */
    if (strcmp(sub, "close") == 0) {
        if (objc != 2) {
            Tcl_WrongNumArgs(interp, 2, objv, "");
            return TCL_ERROR;
        }
        /* Deleting the command triggers DocDelProc which frees everything */
        Tcl_DeleteCommand(interp, Tcl_GetString(objv[0]));
        return TCL_OK;
    }

    Tcl_SetObjResult(interp, Tcl_ObjPrintf(
        "unknown subcommand \"%s\": must be pages, text, info, or close", sub));
    return TCL_ERROR;
}

/* ===================================================================
 * PopplerOpenCmd — ::poppler::open <path> ?-password <pw>?
 *
 * Opens a PDF, creates a per-document command, and returns its name.
 * =================================================================== */

static int
PopplerOpenCmd(ClientData /*cd*/, Tcl_Interp *interp,
               int objc, Tcl_Obj *const objv[])
{
    if (objc < 2 || objc > 4) {
        Tcl_WrongNumArgs(interp, 1, objv, "path ?-password pw?");
        return TCL_ERROR;
    }

    const char *path     = Tcl_GetString(objv[1]);
    const char *password = nullptr;

    if (objc == 4) {
        if (strcmp(Tcl_GetString(objv[2]), "-password") != 0) {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf(
                "bad option \"%s\": must be -password", Tcl_GetString(objv[2])));
            return TCL_ERROR;
        }
        password = Tcl_GetString(objv[3]);
    }

    poppler::document *doc = poppler::document::load_from_file(path);
    if (!doc) {
        Tcl_SetObjResult(interp, Tcl_ObjPrintf(
            "cannot open \"%s\": file not found or not a valid PDF", path));
        return TCL_ERROR;
    }

    /* Unlock if password-protected */
    if (doc->is_locked()) {
        if (!password) {
            delete doc;
            Tcl_SetObjResult(interp, Tcl_ObjPrintf(
                "\"%s\" is password-protected; supply -password", path));
            return TCL_ERROR;
        }
        std::string pw(password);
        /* Try as both owner and user password */
        bool unlocked =
            doc->unlock(pw, pw);
        if (!unlocked || doc->is_locked()) {
            delete doc;
            Tcl_SetObjResult(interp, Tcl_ObjPrintf(
                "wrong password for \"%s\"", path));
            return TCL_ERROR;
        }
    }

    /* Allocate per-document state */
    DocState *ds = new DocState;
    ds->doc = doc;

    /* Generate a unique command name inside the ::poppler namespace */
    static int counter = 0;
    std::string name = "::poppler::doc" + std::to_string(++counter);

    Tcl_CreateObjCommand(interp, name.c_str(), DocObjCmd, ds, DocDelProc);

    Tcl_SetObjResult(interp,
        Tcl_NewStringObj(name.data(), static_cast<int>(name.size())));
    return TCL_OK;
}

/* ===================================================================
 * Package initialisation — called by Tcl when the shared library loads
 * =================================================================== */

extern "C" {

DLLEXPORT int
Tclpoppler_Init(Tcl_Interp *interp)
{
#ifdef USE_TCL_STUBS
    if (Tcl_InitStubs(interp, "8.6", 0) == nullptr)
        return TCL_ERROR;
#endif

    if (Tcl_PkgProvide(interp, "tclpoppler", "1.0") != TCL_OK)
        return TCL_ERROR;

    /* Ensure the ::poppler namespace exists */
    if (Tcl_Eval(interp, "namespace eval ::poppler {}") != TCL_OK)
        return TCL_ERROR;

    Tcl_CreateObjCommand(interp, "::poppler::open",
                         PopplerOpenCmd, nullptr, nullptr);

    return TCL_OK;
}

/* Safe-init: this extension does local file I/O so it is NOT safe for
 * untrusted interpreters; stub provided for completeness only. */
DLLEXPORT int
Tclpoppler_SafeInit(Tcl_Interp *interp)
{
    Tcl_SetResult(interp,
        const_cast<char *>(
            "tclpoppler cannot be loaded into a safe interpreter"),
        TCL_STATIC);
    return TCL_ERROR;
}

} /* extern "C" */
