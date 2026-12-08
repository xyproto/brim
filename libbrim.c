/*
 *  BRIM - Tiny C Compiler
 *
 *  Copyright (c) 2001-2004 Fabrice Bellard
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifndef ONE_SOURCE
# define ONE_SOURCE 1
#endif

#if ONE_SOURCE
#include "brimpp.c"
#include "brimgen.c"
#include "brimdbg.c"
#include "brimasm.c"
#include "brimelf.c"
#include "brimrun.c"
#ifdef BRIM_TARGET_I386
#include "i386-gen.c"
#include "i386-link.c"
#include "i386-asm.c"
#elif defined(BRIM_TARGET_ARM)
#include "arm-gen.c"
#include "arm-link.c"
#include "arm-asm.c"
#elif defined(BRIM_TARGET_ARM64)
#include "arm64-gen.c"
#include "arm64-link.c"
#include "arm64-asm.c"
#elif defined(BRIM_TARGET_C67)
#include "c67-gen.c"
#include "c67-link.c"
#include "brimcoff.c"
#elif defined(BRIM_TARGET_X86_64)
#include "x86_64-gen.c"
#include "x86_64-link.c"
#include "i386-asm.c"
#elif defined(BRIM_TARGET_RISCV64)
#include "riscv64-gen.c"
#include "riscv64-link.c"
#include "riscv64-asm.c"
#else
#error unknown target
#endif
#ifdef BRIM_TARGET_PE
#include "brimpe.c"
#endif
#ifdef BRIM_TARGET_MACHO
#include "brimmacho.c"
#endif
#endif /* ONE_SOURCE */

#include "brim.h"

/********************************************************/
/* global variables */

/* XXX: get rid of this ASAP (or maybe not) */
ST_DATA struct BRIMState *brim_state;
BRIM_SEM(static brim_compile_sem);
/* an array of pointers to memory to be free'd after errors */
ST_DATA void** stk_data;
ST_DATA int nb_stk_data;
/* option -d<num> (for general development purposes) */
ST_DATA int g_debug;

/********************************************************/
#ifdef _WIN32
ST_FUNC char *normalize_slashes(char *path)
{
    char *p;
    for (p = path; *p; ++p)
        if (*p == '\\')
            *p = '/';
    return path;
}

#if defined LIBBRIM_AS_DLL && !defined CONFIG_BRIMDIR
static HMODULE brim_module;
BOOL WINAPI DllMain (HINSTANCE hDll, DWORD dwReason, LPVOID lpReserved)
{
    if (DLL_PROCESS_ATTACH == dwReason)
        brim_module = hDll;
    return TRUE;
}
#else
#define brim_module NULL /* NULL means executable itself */
#endif

#ifndef CONFIG_BRIMDIR
/* on win32, we suppose the lib and includes are at the location of 'brim.exe' */
static inline char *config_brimdir_w32(char *path)
{
    char *p;
    GetModuleFileNameA(brim_module, path, MAX_PATH);
    p = brim_basename(normalize_slashes(strlwr(path)));
    if (p > path)
        --p;
    *p = 0;
    return path;
}
#define CONFIG_BRIMDIR config_brimdir_w32(alloca(MAX_PATH))
#endif

#ifdef BRIM_IS_NATIVE
static void brim_add_systemdir(BRIMState *s)
{
    char buf[1000];
    GetSystemDirectoryA(buf, sizeof buf);
    brim_add_library_path(s, normalize_slashes(buf));
}
#endif
/* for brim -E : On windows (depending on compiler) a FILE*
   must be created by the same module where it is used. */
PUB_FUNC FILE *brim_fopen(const char *f, const char *m) {
    return fopen(f, m);
}
PUB_FUNC int brim_fclose(FILE *f) {
    return fclose(f);
}
#endif
/********************************************************/

PUB_FUNC void brim_enter_state(BRIMState *s1)
{
    if (s1->error_set_jmp_enabled)
        return;
    WAIT_SEM(&brim_compile_sem);
    brim_state = s1;
}

PUB_FUNC void brim_exit_state(BRIMState *s1)
{
    if (s1->error_set_jmp_enabled)
        return;
    brim_state = NULL;
    POST_SEM(&brim_compile_sem);
}

/********************************************************/
/* copy a string and truncate it. */
ST_FUNC char *pstrcpy(char *buf, size_t buf_size, const char *s)
{
    char *q, *q_end;
    int c;

    if (buf_size > 0) {
        q = buf;
        q_end = buf + buf_size - 1;
        while (q < q_end) {
            c = *s++;
            if (c == '\0')
                break;
            *q++ = c;
        }
        *q = '\0';
    }
    return buf;
}

/* strcat and truncate. */
ST_FUNC char *pstrcat(char *buf, size_t buf_size, const char *s)
{
    size_t len;
    len = strlen(buf);
    if (len < buf_size)
        pstrcpy(buf + len, buf_size - len, s);
    return buf;
}

ST_FUNC char *pstrncpy(char *out, size_t buf_size, const char *s, size_t num)
{
    if (num >= buf_size)
        num = buf_size - 1;
    memcpy(out, s, num);
    out[num] = '\0';
    return out;
}

/* extract the basename of a file */
PUB_FUNC char *brim_basename(const char *name)
{
    char *p = (char *)strchr(name, 0);
    while (p > name && !IS_DIRSEP(p[-1]))
        --p;
    return p;
}

/* extract extension part of a file
 *
 * (if no extension, return pointer to end-of-string)
 */
PUB_FUNC char *brim_fileextension (const char *name)
{
    char *b = brim_basename(name);
    char *e = strrchr(b, '.');
    return e ? e : strchr(b, 0);
}

ST_FUNC char *brim_load_text(int fd)
{
    int len = lseek(fd, 0, SEEK_END);
    char *buf = load_data(fd, 0, len + 1);
    buf[len] = 0;
    return buf;
}

/* replace *pp by copy of 'str' or NULL */
static void brim_set_str(char **pp, const char *str)
{
    brim_free(*pp);
    *pp = str ? brim_strdup(str) : NULL;
}

/* set/append 'str' to *pp (separated by 'sep' unless 0) */
static void brim_concat_str(char **pp, const char *str, int sep)
{
    int l = *pp ? strlen(*pp) + !!sep : 0;
    *pp = brim_realloc(*pp, l + strlen(str) + 1);
    if (l && sep) ((*pp)[l - 1] = sep);
    strcpy(*pp + l, str);
}

/********************************************************/
/* memory management */

/* we'll need the actual versions for a minute */
#undef free
#undef realloc

static void *default_reallocator(void *ptr, unsigned long size)
{
    void *ptr1;
    if (size == 0) {
        free(ptr);
        ptr1 = NULL;
    }
    else {
        ptr1 = realloc(ptr, size);
        if (!ptr1) {
            fprintf(stderr, "brim: memory full\n");
            exit (1);
        }
    }
    return ptr1;
}

ST_FUNC void libc_free(void *ptr)
{
    free(ptr);
}

/* defined to be not used */
#define free(p) use_brim_free(p)
#define realloc(p, s) use_brim_realloc(p, s)

/* global so that every brim_alloc()/brim_free() call doesn't need to be changed */
static void *(*reallocator)(void*, unsigned long) = default_reallocator;

LIBBRIMAPI void brim_set_realloc(BRIMReallocFunc *my_realloc)
{
    reallocator = my_realloc ? my_realloc : default_reallocator;
}

/* in case MEM_DEBUG is #defined */
#undef brim_free
#undef brim_malloc
#undef brim_realloc
#undef brim_mallocz
#undef brim_strdup

PUB_FUNC void brim_free(void *ptr)
{
    reallocator(ptr, 0);
}

PUB_FUNC void *brim_malloc(unsigned long size)
{
    return reallocator(0, size);
}

PUB_FUNC void *brim_realloc(void *ptr, unsigned long size)
{
    return reallocator(ptr, size);
}

PUB_FUNC void *brim_mallocz(unsigned long size)
{
    void *ptr;
    ptr = brim_malloc(size);
    if (size)
        memset(ptr, 0, size);
    return ptr;
}

PUB_FUNC char *brim_strdup(const char *str)
{
    char *ptr;
    ptr = brim_malloc(strlen(str) + 1);
    strcpy(ptr, str);
    return ptr;
}

#ifdef MEM_DEBUG

#define MEM_DEBUG_MAGIC1 0xFEEDDEB1
#define MEM_DEBUG_MAGIC2 0xFEEDDEB2
#define MEM_DEBUG_MAGIC3 0xFEEDDEB3
#define MEM_DEBUG_FILE_LEN 40
#define MEM_DEBUG_CHECK3(header) \
    (((unsigned char *) header->magic3) + header->size)
#define MEM_USER_PTR(header) \
    ((char *)header + offsetof(mem_debug_header_t, magic3))
#define MEM_HEADER_PTR(ptr) \
    (mem_debug_header_t *)((char*)ptr - offsetof(mem_debug_header_t, magic3))

struct mem_debug_header {
    unsigned magic1;
    unsigned size;
    struct mem_debug_header *prev;
    struct mem_debug_header *next;
    int line_num;
    char file_name[MEM_DEBUG_FILE_LEN];
    unsigned magic2;
    ALIGNED(16) unsigned char magic3[4];
};

typedef struct mem_debug_header mem_debug_header_t;

BRIM_SEM(static mem_sem);
static mem_debug_header_t *mem_debug_chain;
static unsigned mem_cur_size;
static unsigned mem_max_size;
static int nb_states;

static mem_debug_header_t *malloc_check(void *ptr, const char *msg)
{
    mem_debug_header_t * header = MEM_HEADER_PTR(ptr);
    if (header->magic1 != MEM_DEBUG_MAGIC1 ||
        header->magic2 != MEM_DEBUG_MAGIC2 ||
        read32le(MEM_DEBUG_CHECK3(header)) != MEM_DEBUG_MAGIC3 ||
        header->size == (unsigned)-1) {
        fprintf(stderr, "%s check failed\n", msg);
        if (header->magic1 == MEM_DEBUG_MAGIC1)
            fprintf(stderr, "%s:%u: block allocated here.\n",
                header->file_name, header->line_num);
        exit(1);
    }
    return header;
}

PUB_FUNC void *brim_malloc_debug(unsigned long size, const char *file, int line)
{
    int ofs;
    mem_debug_header_t *header;
    if (!size)
        return NULL;
    header = brim_malloc(sizeof(mem_debug_header_t) + size);
    header->magic1 = MEM_DEBUG_MAGIC1;
    header->magic2 = MEM_DEBUG_MAGIC2;
    header->size = size;
    write32le(MEM_DEBUG_CHECK3(header), MEM_DEBUG_MAGIC3);
    header->line_num = line;
    ofs = strlen(file) + 1 - MEM_DEBUG_FILE_LEN;
    strcpy(header->file_name, file + (ofs > 0 ? ofs : 0));
    WAIT_SEM(&mem_sem);
    header->next = mem_debug_chain;
    header->prev = NULL;
    if (header->next)
        header->next->prev = header;
    mem_debug_chain = header;
    mem_cur_size += size;
    if (mem_cur_size > mem_max_size)
        mem_max_size = mem_cur_size;
    POST_SEM(&mem_sem);
    return MEM_USER_PTR(header);
}

PUB_FUNC void brim_free_debug(void *ptr)
{
    mem_debug_header_t *header;
    if (!ptr)
        return;
    header = malloc_check(ptr, "brim_free");
    WAIT_SEM(&mem_sem);
    mem_cur_size -= header->size;
    header->size = (unsigned)-1;
    if (header->next)
        header->next->prev = header->prev;
    if (header->prev)
        header->prev->next = header->next;
    if (header == mem_debug_chain)
        mem_debug_chain = header->next;
    POST_SEM(&mem_sem);
    brim_free(header);
}

PUB_FUNC void *brim_mallocz_debug(unsigned long size, const char *file, int line)
{
    void *ptr;
    ptr = brim_malloc_debug(size,file,line);
    if (size)
        memset(ptr, 0, size);
    return ptr;
}

PUB_FUNC void *brim_realloc_debug(void *ptr, unsigned long size, const char *file, int line)
{
    mem_debug_header_t *header;
    int mem_debug_chain_update = 0;

    if (!ptr)
        return brim_malloc_debug(size, file, line);
    if (!size) {
        brim_free_debug(ptr);
        return NULL;
    }
    header = malloc_check(ptr, "brim_realloc");
    WAIT_SEM(&mem_sem);
    mem_cur_size -= header->size;
    mem_debug_chain_update = (header == mem_debug_chain);
    header = brim_realloc(header, sizeof(mem_debug_header_t) + size);
    header->size = size;
    write32le(MEM_DEBUG_CHECK3(header), MEM_DEBUG_MAGIC3);
    if (header->next)
        header->next->prev = header;
    if (header->prev)
        header->prev->next = header;
    if (mem_debug_chain_update)
        mem_debug_chain = header;
    mem_cur_size += size;
    if (mem_cur_size > mem_max_size)
        mem_max_size = mem_cur_size;
    POST_SEM(&mem_sem);
    return MEM_USER_PTR(header);
}

PUB_FUNC char *brim_strdup_debug(const char *str, const char *file, int line)
{
    char *ptr;
    ptr = brim_malloc_debug(strlen(str) + 1, file, line);
    strcpy(ptr, str);
    return ptr;
}

PUB_FUNC void brim_memcheck(int d)
{
    WAIT_SEM(&mem_sem);
    nb_states += d;
    if (0 == nb_states && mem_cur_size) {
        mem_debug_header_t *header = mem_debug_chain;
        fflush(stdout);
        fprintf(stderr, "MEM_DEBUG: mem_leak= %d bytes, mem_max_size= %d bytes\n",
            mem_cur_size, mem_max_size);
        while (header) {
            fprintf(stderr, "%s:%u: error: %u bytes leaked\n",
                header->file_name, header->line_num, header->size);
            header = header->next;
        }
        fflush(stderr);
        mem_cur_size = 0;
        mem_max_size = 0;
        mem_debug_chain = NULL;
#if MEM_DEBUG-0 == 2
        exit(2);
#endif
    }
    POST_SEM(&mem_sem);
}

/* restore the debug versions */
#define brim_free(ptr)           brim_free_debug(ptr)
#define brim_malloc(size)        brim_malloc_debug(size, __FILE__, __LINE__)
#define brim_mallocz(size)       brim_mallocz_debug(size, __FILE__, __LINE__)
#define brim_realloc(ptr,size)   brim_realloc_debug(ptr, size, __FILE__, __LINE__)
#define brim_strdup(str)         brim_strdup_debug(str, __FILE__, __LINE__)

#endif /* MEM_DEBUG */

#ifdef _WIN32
# define realpath(file, buf) _fullpath(buf, file, 260)
#endif

/* for #pragma once */
ST_FUNC int normalized_PATHCMP(const char *f1, const char *f2)
{
    char *p1, *p2;
    int ret = 1;
    if (!!(p1 = realpath(f1, NULL))) {
        if (!!(p2 = realpath(f2, NULL))) {
            ret = PATHCMP(p1, p2);
            libc_free(p2); /* realpath() requirement */
        }
        libc_free(p1);
    }
    return ret;
}

/********************************************************/
/* dynarrays */

ST_FUNC void dynarray_add(void *ptab, int *nb_ptr, void *data)
{
    int nb, nb_alloc;
    void **pp;

    nb = *nb_ptr;
    pp = *(void ***)ptab;
    /* every power of two we double array size */
    if ((nb & (nb - 1)) == 0) {
        if (!nb)
            nb_alloc = 1;
        else
            nb_alloc = nb * 2;
        pp = brim_realloc(pp, nb_alloc * sizeof(void *));
        *(void***)ptab = pp;
    }
    pp[nb++] = data;
    *nb_ptr = nb;
}

ST_FUNC void dynarray_reset(void *pp, int *n)
{
    void **p;
    for (p = *(void***)pp; *n; ++p, --*n)
        if (*p)
            brim_free(*p);
    brim_free(*(void**)pp);
    *(void**)pp = NULL;
}

static void dynarray_split(char ***argv, int *argc, const char *p, int sep)
{
    int qot, c;
    CString str;
    for(;;) {
        while (c = (unsigned char)*p, c <= ' ' && c != '\0')
            ++p;
        if (c == '\0')
            break;
        cstr_new(&str);
        qot = 0;
        do {
            ++p;
            if (sep) { /* e.g. to split -Wl,-opt,arg */
                if (c == sep)
                    break;
            } else {
                /* e.g. for brim_set_options() or "brim @listfile" */
                if (c == '\\' && (*p == '"' || *p == '\\')) {
                    c = *p++;
                } else if (c == '"') {
                    qot ^= 1;
                    continue;
                } else if (c <= ' ' && !qot) {
                    break;
                }
            }
            cstr_ccat(&str, c);
        } while (c = (unsigned char)*p, c != '\0');
        cstr_ccat(&str, '\0');
        //printf("<%s>\n", str.data);
        dynarray_add(argv, argc, str.data);
    }
}

static void brim_split_path(BRIMState *s, void *p_ary, int *p_nb_ary, const char *in)
{
    const char *p;
    do {
        int c;
        CString str;

        cstr_new(&str);
        for (p = in; c = *p, c != '\0' && c != PATHSEP[0]; ++p) {
            if (c == '{' && p[1] && p[2] == '}') {
                c = p[1], p += 2;
                if (c == 'B')
                    cstr_cat(&str, s->brim_lib_path, -1);
                if (c == 'R')
                    cstr_cat(&str, CONFIG_SYSROOT, -1);
                if (c == 'f' && file) {
                    /* substitute current file's dir */
                    const char *f = file->true_filename;
                    const char *b = brim_basename(f);
                    if (b > f)
                        cstr_cat(&str, f, b - f - 1);
                    else
                        cstr_cat(&str, ".", 1);
                }
            } else {
                cstr_ccat(&str, c);
            }
        }
        if (str.size) {
            cstr_ccat(&str, '\0');
            dynarray_add(p_ary, p_nb_ary, str.data);
        }
        in = p+1;
    } while (*p);
}

/********************************************************/
/* warning / error */

/* warn_... option bits */
#define WARN_ON  1 /* warning is on (-Woption) */
#define WARN_ERR 2 /* warning is an error (-Werror=option) */
#define WARN_NOE 4 /* warning is not an error (-Wno-error=option) */

/* error1() modes */
enum { ERROR_WARN, ERROR_NOABORT, ERROR_ERROR };

static void error1(int mode, const char *fmt, va_list ap)
{
    BufferedFile **pf, *f;
    BRIMState *s1 = brim_state;
    CString cs;
    int line = 0;

    brim_exit_state(s1);

    if (mode == ERROR_WARN) {
        if (s1->warn_error)
            mode = ERROR_ERROR;
        if (s1->warn_num) {
            /* handle brim_warning_c(warn_option)(fmt, ...) */
            int wopt = *(&s1->warn_none + s1->warn_num);
            s1->warn_num = 0;
            if (0 == (wopt & WARN_ON))
                return;
            if (wopt & WARN_ERR)
                mode = ERROR_ERROR;
            if (wopt & WARN_NOE)
                mode = ERROR_WARN;
        }
        if (s1->warn_none)
            return;
    }

    cstr_new(&cs);
    if (fmt[0] == '%' && fmt[1] == 'i' && fmt[2] == ':')
        line = va_arg(ap, int), fmt += 3;
    f = NULL;
    if (s1->error_set_jmp_enabled) { /* we're called while parsing a file */
        /* use upper file if inline ":asm:" or token ":paste:" */
        for (f = file; f && f->filename[0] == ':'; f = f->prev)
            ;
    }
    if (f) {
        for(pf = s1->include_stack; pf < s1->include_stack_ptr; pf++)
            cstr_printf(&cs, "In file included from %s:%d:\n",
                (*pf)->filename, (*pf)->line_num - 1);
        if (0 == line)
            line = f->line_num - ((tok_flags & TOK_FLAG_BOL) && !macro_ptr);
        cstr_printf(&cs, "%s:%d: ", f->filename, line);
    } else if (s1->current_filename) {
        cstr_printf(&cs, "%s: ", s1->current_filename);
    } else {
        cstr_printf(&cs, "brim: ");
    }
    cstr_printf(&cs, mode == ERROR_WARN ? "warning: " : "error: ");
    if (pp_expr > 1)
        pp_error(&cs); /* special handler for preprocessor expression errors */
    else
        cstr_vprintf(&cs, fmt, ap);
    if (!s1->error_func) {
        /* default case: stderr */
        if (s1 && s1->output_type == BRIM_OUTPUT_PREPROCESS && s1->ppfp == stdout)
            printf("\n"); /* print a newline during brim -E */
        fflush(stdout); /* flush -v output */
        fprintf(stderr, "%s\n", (char*)cs.data);
        fflush(stderr); /* print error/warning now (win32) */
    } else {
        s1->error_func(s1->error_opaque, (char*)cs.data);
    }
    cstr_free(&cs);
    if (mode != ERROR_WARN)
        s1->nb_errors++;
    if (mode == ERROR_ERROR && s1->error_set_jmp_enabled) {
        while (nb_stk_data)
            brim_free(*(void**)stk_data[--nb_stk_data]);
        longjmp(s1->error_jmp_buf, 1);
    }
}

LIBBRIMAPI void brim_set_error_func(BRIMState *s, void *error_opaque, BRIMErrorFunc *error_func)
{
    s->error_opaque = error_opaque;
    s->error_func = error_func;
}

/* error without aborting current compilation */
PUB_FUNC int _brim_error_noabort(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    error1(ERROR_NOABORT, fmt, ap);
    va_end(ap);
    return -1;
}

#undef _brim_error
PUB_FUNC void _brim_error(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    error1(ERROR_ERROR, fmt, ap);
    exit(1);
}
#define _brim_error use_brim_error_noabort

PUB_FUNC void _brim_warning(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    error1(ERROR_WARN, fmt, ap);
    va_end(ap);
}


/********************************************************/
/* I/O layer */

ST_FUNC void brim_open_bf(BRIMState *s1, const char *filename, int initlen)
{
    BufferedFile *bf;
    int buflen = initlen ? initlen : IO_BUF_SIZE;

    bf = brim_mallocz(sizeof(BufferedFile) + buflen);
    bf->buf_ptr = bf->buffer;
    bf->buf_end = bf->buffer + initlen;
    bf->buf_end[0] = CH_EOB; /* put eob symbol */
    pstrcpy(bf->filename, sizeof(bf->filename), filename);
#ifdef _WIN32
    normalize_slashes(bf->filename);
#endif
    bf->true_filename = bf->filename;
    bf->line_num = 1;
    bf->ifdef_stack_ptr = s1->ifdef_stack_ptr;
    bf->fd = -1;
    bf->prev = file;
    bf->prev_tok_flags = tok_flags;
    file = bf;
    tok_flags = TOK_FLAG_BOL | TOK_FLAG_BOF;
}

ST_FUNC void brim_close(void)
{
    BRIMState *s1 = brim_state;
    BufferedFile *bf = file;
    if (bf->fd > 0) {
        close(bf->fd);
        total_lines += bf->line_num - 1;
    }
    if (bf->true_filename != bf->filename)
        brim_free(bf->true_filename);
    file = bf->prev;
    tok_flags = bf->prev_tok_flags;
    brim_free(bf);
}

static int _brim_open(BRIMState *s1, const char *filename)
{
    int fd;
    if (strcmp(filename, "-") == 0)
        fd = 0, filename = "<stdin>";
    else
        fd = open(filename, O_RDONLY | O_BINARY);
    if ((s1->verbose == 2 && fd >= 0) || s1->verbose == 3)
        printf("%s %*s%s\n", fd < 0 ? "nf":"->",
               (int)(s1->include_stack_ptr - s1->include_stack), "", filename);
    return fd;
}

ST_FUNC int brim_open(BRIMState *s1, const char *filename)
{
    int fd = _brim_open(s1, filename);
    if (fd < 0)
        return -1;
    brim_open_bf(s1, filename, 0);
    file->fd = fd;
    return 0;
}

/* compile the file opened in 'file'. Return non zero if errors. */
static int brim_compile(BRIMState *s1, int filetype, const char *str, int fd)
{
    /* Here we enter the code section where we use the global variables for
       parsing and code generation (brimpp.c, brimgen.c, <target>-gen.c).
       Other threads need to wait until we're done.

       Alternatively we could use thread local storage for those global
       variables, which may or may not have advantages */

    brim_enter_state(s1);
    s1->error_set_jmp_enabled = 1;

    if (setjmp(s1->error_jmp_buf) == 0) {

        if (fd == -1) {
            int len = strlen(str);
            brim_open_bf(s1, "<string>", len);
            memcpy(file->buffer, str, len);
        } else {
            brim_open_bf(s1, str, 0);
            file->fd = fd;
        }

        preprocess_start(s1, filetype);
        brimgen_init(s1);

        if (s1->output_type == BRIM_OUTPUT_PREPROCESS) {
            brim_preprocess(s1);
        } else {
            brimelf_begin_file(s1);
            if (filetype & (AFF_TYPE_ASM | AFF_TYPE_ASMPP)) {
                brim_assemble(s1, !!(filetype & AFF_TYPE_ASMPP));
            } else {
                brimgen_compile(s1);
            }
            brimelf_end_file(s1);
        }
    }
    brimgen_finish(s1);
    preprocess_end(s1);
    s1->error_set_jmp_enabled = 0;
    brim_exit_state(s1);
    return s1->nb_errors != 0 ? -1 : 0;
}

LIBBRIMAPI int brim_compile_string(BRIMState *s, const char *str)
{
    return brim_compile(s, s->filetype, str, -1);
}

/* define a preprocessor symbol. value can be NULL, sym can be "sym=val" */
LIBBRIMAPI void brim_define_symbol(BRIMState *s1, const char *sym, const char *value)
{
    const char *eq;
    if (NULL == (eq = strchr(sym, '=')))
        eq = strchr(sym, 0);
    if (NULL == value)
        value = *eq ? eq + 1 : "1";
    cstr_printf(&s1->cmdline_defs, "#define %.*s %s\n", (int)(eq-sym), sym, value);
}

/* undefine a preprocessor symbol */
LIBBRIMAPI void brim_undefine_symbol(BRIMState *s1, const char *sym)
{
    cstr_printf(&s1->cmdline_defs, "#undef %s\n", sym);
}


LIBBRIMAPI BRIMState *brim_new(void)
{
    BRIMState *s;

    s = brim_mallocz(sizeof(BRIMState));
#ifdef MEM_DEBUG
    brim_memcheck(1);
#endif

#undef gnu_ext
    s->gnu_ext = 1;
    s->brim_ext = 1;
    s->nocommon = 1;
    s->dollars_in_identifiers = 1; /*on by default like in gcc/clang*/
    s->cversion = 199901; /* default unless -std=c11 is supplied */
    s->warn_implicit_function_declaration = 1;
    s->warn_discarded_qualifiers = 1;
    s->ms_extensions = 1;
    s->unwind_tables = 1;

#ifdef CHAR_IS_UNSIGNED
    s->char_is_unsigned = 1;
#endif
#ifdef BRIM_TARGET_I386
    s->seg_size = 32;
#endif
    /* enable this if you want symbols with leading underscore on windows: */
#if defined BRIM_TARGET_MACHO /* || defined BRIM_TARGET_PE */
    s->leading_underscore = 1;
#endif
#ifdef BRIM_ARM_HARDFLOAT
    s->float_abi = ARM_HARD_FLOAT;
#endif
#if defined BRIM_TARGET_ARM64 && defined BRIM_TARGET_PE
    s->pe_dll_characteristics = 0x8160;
#endif
#ifdef CONFIG_NEW_DTAGS
    s->enable_new_dtags = 1;
#endif
    s->ppfp = stdout;
    /* might be used in error() before preprocess_start() */
    s->include_stack_ptr = s->include_stack;

    brim_set_lib_path(s, CONFIG_BRIMDIR);
#ifdef CONFIG_BRIM_SWITCHES /* predefined options */
    brim_set_options(s, CONFIG_BRIM_SWITCHES);
#endif
    return s;
}

LIBBRIMAPI void brim_delete(BRIMState *s1)
{
    /* free sections */
    brimelf_delete(s1);

    /* free library paths */
    dynarray_reset(&s1->library_paths, &s1->nb_library_paths);
    dynarray_reset(&s1->crt_paths, &s1->nb_crt_paths);

    /* free include paths */
    dynarray_reset(&s1->include_paths, &s1->nb_include_paths);
    dynarray_reset(&s1->sysinclude_paths, &s1->nb_sysinclude_paths);

    brim_free(s1->brim_lib_path);
    brim_free(s1->soname);
    brim_free(s1->rpath);
    brim_free(s1->elfint);
    brim_free(s1->elf_entryname);
    brim_free(s1->init_symbol);
    brim_free(s1->fini_symbol);
    brim_free(s1->mapfile);
    brim_free(s1->outfile);
    brim_free(s1->deps_outfile);
#if defined BRIM_TARGET_MACHO
    brim_free(s1->install_name);
#endif
    dynarray_reset(&s1->files, &s1->nb_files);
    dynarray_reset(&s1->target_deps, &s1->nb_target_deps);
    dynarray_reset(&s1->pragma_libs, &s1->nb_pragma_libs);
    dynarray_reset(&s1->argv, &s1->argc);
    dynarray_reset(&s1->link_argv, &s1->link_argc);
    cstr_free(&s1->cmdline_defs);
    cstr_free(&s1->cmdline_incl);
    brim_free(s1->dState);
#ifdef BRIM_IS_NATIVE
    /* free runtime memory */
    brim_run_free(s1);
#endif
    /* free loaded dlls array */
    dynarray_reset(&s1->loaded_dlls, &s1->nb_loaded_dlls);
    brim_free(s1);
#ifdef MEM_DEBUG
    brim_memcheck(-1);
#endif
}

LIBBRIMAPI int brim_set_output_type(BRIMState *s, int output_type)
{
#ifdef CONFIG_BRIM_PIE
    if (output_type == BRIM_OUTPUT_EXE)
        output_type |= BRIM_OUTPUT_DYN;
#endif
    s->output_type = output_type;

    if (!s->nostdinc) {
        /* default include paths */
        /* -isystem paths have already been handled */
        brim_add_sysinclude_path(s, CONFIG_BRIM_SYSINCLUDEPATHS);
    }

    if (output_type == BRIM_OUTPUT_PREPROCESS) {
        s->do_debug = 0;
        return 0;
    }

    /* add sections */
    brimelf_new(s);

    if (output_type == BRIM_OUTPUT_OBJ) {
        /* always elf for objects */
        s->output_format = BRIM_OUTPUT_FORMAT_ELF;
        return 0;
    }

    if (!s->nostdlib_paths)
        brim_add_library_path(s, CONFIG_BRIM_LIBPATHS);

#ifdef BRIM_TARGET_PE
# ifdef BRIM_IS_NATIVE
    /* allow linking with system dll's directly */
    brim_add_systemdir(s);
# endif

#elif defined BRIM_TARGET_MACHO
# ifdef BRIM_IS_NATIVE
    brim_add_macos_sdkpath(s);
# endif

#else
    /* paths for crt objects */
    brim_split_path(s, &s->crt_paths, &s->nb_crt_paths, CONFIG_BRIM_CRTPREFIX);
    if (output_type != BRIM_OUTPUT_MEMORY && !s->nostdlib)
        brimelf_add_crtbegin(s); /* may produce errors */
#endif
    return s->nb_errors ? -1 : 0;
}

LIBBRIMAPI int brim_add_include_path(BRIMState *s, const char *pathname)
{
    brim_split_path(s, &s->include_paths, &s->nb_include_paths, pathname);
    return 0;
}

LIBBRIMAPI int brim_add_sysinclude_path(BRIMState *s, const char *pathname)
{
    brim_split_path(s, &s->sysinclude_paths, &s->nb_sysinclude_paths, pathname);
    return 0;
}

LIBBRIMAPI int brim_add_library_path(BRIMState *s, const char *pathname)
{
    brim_split_path(s, &s->library_paths, &s->nb_library_paths, pathname);
    return 0;
}

LIBBRIMAPI void brim_set_lib_path(BRIMState *s, const char *path)
{
    brim_set_str(&s->brim_lib_path, path);
}

/* add/update a 'DLLReference', Just find if level == -1  */
ST_FUNC DLLReference *brim_add_dllref(BRIMState *s1, const char *dllname, int level)
{
    DLLReference *ref = NULL;
    int i;
    for (i = 0; i < s1->nb_loaded_dlls; i++)
        if (0 == strcmp(s1->loaded_dlls[i]->name, dllname)) {
            ref = s1->loaded_dlls[i];
            break;
        }
    if (level == -1)
        return ref;
    if (ref) {
        if (level < ref->level)
            ref->level = level;
        ref->found = 1;
        return ref;
    }
    ref = brim_mallocz(sizeof(DLLReference) + strlen(dllname));
    strcpy(ref->name, dllname);
    dynarray_add(&s1->loaded_dlls, &s1->nb_loaded_dlls, ref);
    ref->level = level;
    ref->index = s1->nb_loaded_dlls;
    return ref;
}

static int brim_add_binary(BRIMState *s1, int flags, const char *filename, int fd)
{
    ElfW(Ehdr) ehdr;
    int obj_type;
    const char *saved_filename = s1->current_filename;
    int ret = 0;

    s1->current_filename = filename;
    obj_type = brim_object_type(fd, &ehdr);
    lseek(fd, 0, SEEK_SET);

    switch (obj_type) {

    case AFF_BINTYPE_REL:
        ret = brim_load_object_file(s1, fd, 0);
        break;

    case AFF_BINTYPE_AR:
        ret = brim_load_archive(s1, fd, !(flags & AFF_WHOLE_ARCHIVE));
        break;

#if defined BRIM_TARGET_UNIX
    case AFF_BINTYPE_DYN:
        if (s1->output_type == BRIM_OUTPUT_MEMORY) {
#ifdef BRIM_IS_NATIVE
            void* dl = dlopen(filename, RTLD_GLOBAL | RTLD_LAZY);
            if (dl)
                brim_add_dllref(s1, filename, 0)->handle = dl;
            else
                ret = FILE_NOT_RECOGNIZED;
#endif
        } else
            ret = brim_load_dll(s1, fd, filename, (flags & AFF_REFERENCED_DLL) != 0);
        break;

    default:
        /* as GNU ld, consider it is an ld script if not recognized */
        ret = brim_load_ldscript(s1, fd);
        break;

#elif defined BRIM_TARGET_MACHO
    case AFF_BINTYPE_DYN:
    case_dyn_or_tbd:
        if (s1->output_type == BRIM_OUTPUT_MEMORY) {
#ifdef BRIM_IS_NATIVE
            void* dl;
            const char* soname = filename;
            char *tmp = 0;
            if (obj_type != AFF_BINTYPE_DYN) {
                tmp = macho_tbd_soname(fd);
                if (tmp)
                    soname = tmp;
            }
            dl = dlopen(soname, RTLD_GLOBAL | RTLD_LAZY);
            if (dl)
                brim_add_dllref(s1, soname, 0)->handle = dl;
            else
                ret = FILE_NOT_RECOGNIZED;
	    brim_free(tmp);
#endif
        } else if (obj_type == AFF_BINTYPE_DYN) {
            ret = macho_load_dll(s1, fd, filename, (flags & AFF_REFERENCED_DLL) != 0);
        } else {
            ret = macho_load_tbd(s1, fd, filename, (flags & AFF_REFERENCED_DLL) != 0);
        }
        if (ret)
            ret = FILE_NOT_RECOGNIZED;
        break;

    default:
    {
        const char *ext = brim_fileextension(filename);
        if (!strcmp(ext, ".tbd"))
            goto case_dyn_or_tbd;
        if (!strcmp(ext, ".dylib")) {
            obj_type = AFF_BINTYPE_DYN;
            goto case_dyn_or_tbd;
        }
        ret = FILE_NOT_RECOGNIZED;
        break;
    }

#elif defined BRIM_TARGET_PE
    default:
        if (pe_load_file(s1, fd, filename))
            ret = FILE_NOT_RECOGNIZED;
        break;
#endif

#ifdef BRIM_TARGET_COFF
    case AFF_BINTYPE_C67:
        ret = brim_load_coff(s1, fd);
        break;
#endif
    }

    close(fd);
    s1->current_filename = saved_filename;
    if (ret == FILE_NOT_RECOGNIZED)
        return brim_error_noabort("%s: unrecognized file type", filename);
    return ret;
}

/* OpenBSD: choose latest from libxxx.so.x.y versions */
#if defined TARGETOS_OpenBSD && !defined _WIN32
#include <glob.h>
static int brim_glob_so(BRIMState *s1, const char *pattern, char *buf, int size)
{
    const char *star;
    glob_t g;
    char *p;
    int i, v, v1, v2, v3;

    star = strchr(pattern, '*');
    if (!star || glob(pattern, 0, NULL, &g))
        return -1;
    for (v = -1, i = 0; i < g.gl_pathc; ++i) {
        p = g.gl_pathv[i];
        if (2 != sscanf(p + (star - pattern), "%d.%d.%d", &v1, &v2, &v3))
            continue;
        if ((v1 = v1 * 1000 + v2) > v)
            v = v1, pstrcpy(buf, size, p);
    }
    globfree(&g);
    return v;
}
#endif

static int guess_filetype(const char *filename)
{
    int filetype = 0;
    if (1) {
        /* use a file extension to detect a filetype */
        const char *ext = brim_fileextension(filename);
        if (ext[0]) {
            ext++;
            if (!strcmp(ext, "S"))
                filetype = AFF_TYPE_ASMPP;
            else if (!strcmp(ext, "s"))
                filetype = AFF_TYPE_ASM;
            else if (!PATHCMP(ext, "c")
                     || !PATHCMP(ext, "h")
                     || !PATHCMP(ext, "i"))
                filetype = AFF_TYPE_C;
            else
                filetype |= AFF_TYPE_BIN;
        } else {
            filetype = AFF_TYPE_C;
        }
    }
    return filetype;
}

ST_FUNC int brim_add_file_internal(BRIMState *s1, const char *filename, int flags)
{
    int fd;

#if defined TARGETOS_OpenBSD && !defined _WIN32
    char buf[1024];
    if (brim_glob_so(s1, filename, buf, sizeof buf) >= 0)
        filename = buf;
#endif

    if (0 == (flags & AFF_TYPE_MASK))
        flags |= guess_filetype(filename);

    /* ignore binary files with -E */
    if (s1->output_type == BRIM_OUTPUT_PREPROCESS
        && (flags & AFF_TYPE_BIN))
        return 0;

    /* open the file */
    fd = _brim_open(s1, filename);
    if (fd < 0) {
        if (flags & AFF_PRINT_ERROR)
            brim_error_noabort("file '%s' not found", filename);
        return FILE_NOT_FOUND;
    }

    if (flags & AFF_TYPE_BIN)
        return brim_add_binary(s1, flags, filename, fd);

    dynarray_add(&s1->target_deps, &s1->nb_target_deps, brim_strdup(filename));
    return brim_compile(s1, flags, filename, fd);
}

LIBBRIMAPI int brim_add_file(BRIMState *s, const char *filename)
{
    return brim_add_file_internal(s, filename, s->filetype | AFF_PRINT_ERROR);
}

static int brim_add_library_internal(BRIMState *s1, const char *fmt,
    const char *filename, int flags, char **paths, int nb_paths)
{
    char buf[1024];
    int i, ret;

    for(i = 0; i < nb_paths; i++) {
        snprintf(buf, sizeof(buf), fmt, paths[i], filename);
        ret = brim_add_file_internal(s1, buf, flags & ~AFF_PRINT_ERROR);
        if (ret != FILE_NOT_FOUND)
            return ret;
    }
    if (flags & AFF_PRINT_ERROR)
        brim_error_noabort("%s '%s' not found",
            flags & AFF_TYPE_LIB ? "library" : "file", filename);
    return FILE_NOT_FOUND;
}

/* find and load a dll. Return non zero if not found */
ST_FUNC int brim_add_dll(BRIMState *s, const char *filename, int flags)
{
    return brim_add_library_internal(s, "%s/%s", filename, flags,
        s->library_paths, s->nb_library_paths);
}

/* find [cross-]libbrim1.a and brim helper objects in library path */
ST_FUNC int brim_add_support(BRIMState *s1, const char *filename)
{
    char buf[100];
    if (CONFIG_BRIM_CROSSPREFIX[0])
        filename = strcat(strcpy(buf, CONFIG_BRIM_CROSSPREFIX), filename);
    return brim_add_dll(s1, filename, AFF_PRINT_ERROR);
}

#ifdef BRIM_TARGET_UNIX
ST_FUNC int brim_add_crt(BRIMState *s1, const char *filename)
{
    return brim_add_library_internal(s1, "%s/%s",
        filename, AFF_PRINT_ERROR, s1->crt_paths, s1->nb_crt_paths);
}
#endif

/* the library name is the same as the argument of the '-l' option */
LIBBRIMAPI int brim_add_library(BRIMState *s, const char *libraryname)
{
    static const char * const libs[] = {
#if defined BRIM_TARGET_PE
        "%s/%s.def", "%s/lib%s.def", "%s/%s.dll", "%s/lib%s.dll",
#elif defined BRIM_TARGET_MACHO
        "%s/lib%s.dylib", "%s/lib%s.tbd",
#elif defined TARGETOS_OpenBSD
        "%s/lib%s.so.*",
#else
        "%s/lib%s.so",
#endif
        "%s/lib%s.a",
        NULL
    };
    int flags = AFF_TYPE_LIB | (s->filetype & AFF_WHOLE_ARCHIVE);
    /* if libraryname begins with a colon, it means search lib paths for
       exactly the following file, without lib prefix or anything */
    if (*libraryname == ':') {
        libraryname++;
    } else {
        const char * const *pp = libs;
        if (s->static_link)
            pp += sizeof(libs) / sizeof(*libs) - 2; /* only "%s/lib%s.a" */
        while (*pp) {
            int ret = brim_add_library_internal(s, *pp,
                libraryname, flags, s->library_paths, s->nb_library_paths);
            if (ret != FILE_NOT_FOUND)
                return ret;
            ++pp;
        }
    }
    /* fallback to try file without pre- or sufffix */
    return brim_add_dll(s, libraryname, flags | AFF_PRINT_ERROR);
}

/* handle #pragma comment(lib,) */
ST_FUNC void brim_add_pragma_libs(BRIMState *s1)
{
    int i;
    for (i = 0; i < s1->nb_pragma_libs; i++)
        brim_add_library(s1, s1->pragma_libs[i]);
}

/********************************************************/
/* options parser */

static int strstart(const char *val, const char **str)
{
    const char *p, *q;
    p = *str;
    q = val;
    while (*q) {
        if (*p != *q)
            return 0;
        p++;
        q++;
    }
    *str = p;
    return 1;
}

struct lopt {
    BRIMState *s;
    const char *opt, *arg;
    int match;
};

/* match linker option */
static int link_option(struct lopt *o, const char *q)
{
    const char *p;
    int c, r;
redo:
    /* there should be 1 or 2 dashes */
    p = o->opt;
    if (*p++ != '-')
        return 0;
    if (*p == '-')
        p++;
    r = 1;
    if (q[0] == '?') { /* check for no-/disable- prefix */
        ++q;
        if (p[0] == 'n' && p[1] == 'o' && p[2] == '-')
            p += 3, r = -1;
#ifdef BRIM_TARGET_PE
        else if (0 == memcmp(p, "disable-", 8))
            p += 8, r = -1;
#endif
    }
    while ((c = *q) == *p) {
        if (c == '\0')
            goto succ; /* -Wl,-opt */
        ++p;
        if (c == '=')
            goto succ; /* -Wl,-opt=arg */
        ++q;
    }
    if (*p == '\0') {
        if (c == '|')
            goto succ;
        if (c == '=' || c == ':') {
            if (o->s->link_optind + 1 < o->s->link_argc) {
                p = o->s->link_argv[++o->s->link_optind];
                goto succ; /* -Wl,-opt,arg */
            }
            o->match = 1; /* -Wl,-opt -Wl,arg */
            return 0;
        }
    } else if (c == ':')
        goto succ; /* -Wl,-Iarg */
    while (*q)
        if (*q++ == '|')
            goto redo;
    return 0;
succ:
    o->arg = p;
    //printf("set %s '%s'\n", o->opt, o->arg);
    return r;
}

static void args_parser_add_file(BRIMState *s, const char* filename, int filetype);

#define SET_OR_CLEAR(v,f) (v = r > 0 ? v | f : v & ~f)
#define SET_OR_CLEAR_2(v,f1,f2) (v = r > 0 ? v | f1 : v & ~f2)

/* set linker options */
static int brim_set_linker(BRIMState *s, const char *optarg)
{
    BRIMState *s1 = s;

    dynarray_split(&s1->link_argv, &s1->link_argc, optarg, ',');

    while (s->link_optind < s->link_argc) {
        char *end = NULL;
        int ignoring = 0;
        struct lopt o = {0};
        int r;
        o.s = s;
        o.opt = s->link_argv[s->link_optind];

        if (link_option(&o, "Bsymbolic")) {
            s->symbolic = 1;
        } else if (link_option(&o, "nostdlib")) {
            s->nostdlib_paths = 1;
        } else if (link_option(&o, "e=|entry=")) {
            brim_set_str(&s->elf_entryname, o.arg);
        } else if (link_option(&o, "image-base=|Ttext=")) {
            s->text_addr = strtoull(o.arg, &end, 16);
            s->has_text_addr = 1;
        } else if (link_option(&o, "init=")) {
            brim_set_str(&s->init_symbol, o.arg);
            ignoring = 1;
        } else if (link_option(&o, "fini=")) {
            brim_set_str(&s->fini_symbol, o.arg);
            ignoring = 1;
        } else if (link_option(&o, "Map=")) {
            brim_set_str(&s->mapfile, o.arg);
            ignoring = 1;
        } else if (link_option(&o, "oformat=")) {
#if defined BRIM_TARGET_PE
            if (0 == strncmp("pe-", o.arg, 3))
#elif PTR_SIZE == 8
            if (0 == strncmp("elf64-", o.arg, 6))
#else
            if (0 == strncmp("elf32-", o.arg, 6))
#endif
                s->output_format = BRIM_OUTPUT_FORMAT_ELF;
            else if (0==strcmp("binary", o.arg))
                s->output_format = BRIM_OUTPUT_FORMAT_BINARY;
#if defined BRIM_TARGET_COFF
            else if (0==strcmp("coff", o.arg))
                s->output_format = BRIM_OUTPUT_FORMAT_COFF;
#endif
            else
                goto err;
        } else if (link_option(&o, "export-all-symbols|export-dynamic|E")) {
            s->rdynamic = 1;
        } else if (link_option(&o, "rpath=")) {
            brim_concat_str(&s->rpath, o.arg, ':');
        } else if (link_option(&o, "dynamic-linker=|I:")) {
            brim_set_str(&s->elfint, o.arg);
        } else if (link_option(&o, "enable-new-dtags")) {
            s->enable_new_dtags = 1;
        } else if (link_option(&o, "section-alignment=")) {
            s->section_align = strtoul(o.arg, &end, 16);
        } else if (link_option(&o, "soname=|install_name=")) {
            brim_set_str(&s->soname, o.arg);
        } else if (!!(r = link_option(&o, "?whole-archive"))) {
            SET_OR_CLEAR(s->filetype, AFF_WHOLE_ARCHIVE);
        } else if (link_option(&o, "znodelete")) {
            s->znodelete = 1;
#ifdef BRIM_TARGET_PE
        } else if (link_option(&o, "large-address-aware")) {
            s->pe_characteristics |= 0x20;
        } else if (!!(r = link_option(&o, "?dynamicbase"))) {
            SET_OR_CLEAR_2(s1->pe_dll_characteristics, 0x40, 0x60);
        } else if (!!(r = link_option(&o, "?high-entropy-va"))) {
            SET_OR_CLEAR_2(s1->pe_dll_characteristics, 0x60, 0x20);
        } else if (!!(r = link_option(&o, "?nxcompat"))) {
            SET_OR_CLEAR(s1->pe_dll_characteristics, 0x100);
        } else if (!!(r = link_option(&o, "?tsaware"))) {
            SET_OR_CLEAR(s1->pe_dll_characteristics, 0x8000);
        } else if (link_option(&o, "file-alignment=")) {
            s->pe_file_align = strtoul(o.arg, &end, 16);
        } else if (link_option(&o, "stack=")) {
            s->pe_stack_size = strtoul(o.arg, &end, 10);
        } else if (link_option(&o, "subsystem=")) {
            if (pe_setsubsy(s, o.arg) < 0)
                goto err;
#elif defined BRIM_TARGET_MACHO
        } else if (link_option(&o, "all_load")) {
	    s->filetype |= AFF_WHOLE_ARCHIVE;
        } else if (link_option(&o, "force_load=")) {
            args_parser_add_file(s, o.arg, AFF_TYPE_LIB | AFF_WHOLE_ARCHIVE);
        } else if (link_option(&o, "single_module")) {
            ignoring = 1;
#endif
        } else if (link_option(&o, "as-needed")) {
            ignoring = 1;
        } else if (link_option(&o, "O")) {
            ignoring = 1;
        } else if (link_option(&o, "z=")) {
            ignoring = 1;
        } else if (link_option(&o, "L:")) {
            brim_add_library_path(s, o.arg);
        } else if (link_option(&o, "l:")) {
            args_parser_add_file(s, o.arg, AFF_TYPE_LIB | (s->filetype & ~AFF_TYPE_MASK));
        } else if (o.match) {
            return 0; /* expecting argument with next '-Wl,' */
        } else {
    err:
            return brim_error_noabort("unsupported linker option '%s'", o.opt);
        }
        if (ignoring)
            brim_warning_c(warn_unsupported)("unsupported linker option '%s'", o.opt);
        ++s->link_optind;
    }
    return 0;
}

typedef struct BRIMOption {
    const char *name;
    uint16_t index;
    uint16_t flags;
} BRIMOption;

enum {
    BRIM_OPTION_ignored = 0,
    BRIM_OPTION_HELP,
    BRIM_OPTION_HELP2,
    BRIM_OPTION_v,
    BRIM_OPTION_I,
    BRIM_OPTION_D,
    BRIM_OPTION_U,
    BRIM_OPTION_P,
    BRIM_OPTION_L,
    BRIM_OPTION_B,
    BRIM_OPTION_l,
    BRIM_OPTION_bench,
    BRIM_OPTION_bt,
    BRIM_OPTION_b,
    BRIM_OPTION_g,
    BRIM_OPTION_c,
    BRIM_OPTION_dumpmachine,
    BRIM_OPTION_dumpversion,
    BRIM_OPTION_d,
    BRIM_OPTION_static,
    BRIM_OPTION_std,
    BRIM_OPTION_shared,
    BRIM_OPTION_soname,
    BRIM_OPTION_o,
    BRIM_OPTION_r,
    BRIM_OPTION_Wl,
    BRIM_OPTION_Wp,
    BRIM_OPTION_W,
    BRIM_OPTION_O,
    BRIM_OPTION_mfloat_abi,
    BRIM_OPTION_m,
    BRIM_OPTION_f,
    BRIM_OPTION_isystem,
    BRIM_OPTION_iwithprefix,
    BRIM_OPTION_include,
    BRIM_OPTION_nostdinc,
    BRIM_OPTION_nostdlib,
    BRIM_OPTION_print_search_dirs,
    BRIM_OPTION_rdynamic,
    BRIM_OPTION_pthread,
    BRIM_OPTION_run,
    BRIM_OPTION_rstdin,
    BRIM_OPTION_w,
    BRIM_OPTION_E,
    BRIM_OPTION_M,
    BRIM_OPTION_MD,
    BRIM_OPTION_MF,
    BRIM_OPTION_MM,
    BRIM_OPTION_MMD,
    BRIM_OPTION_MP,
    BRIM_OPTION_x,
    BRIM_OPTION_ar,
    BRIM_OPTION_impdef,
    /* macho */
    BRIM_OPTION_dynamiclib,
    BRIM_OPTION_flat_namespace,
    BRIM_OPTION_two_levelnamespace,
    BRIM_OPTION_undefined,
    BRIM_OPTION_install_name,
    BRIM_OPTION_compatibility_version ,
    BRIM_OPTION_current_version,
};

#define BRIM_OPTION_HAS_ARG 0x0001
#define BRIM_OPTION_NOSEP   0x0002 /* cannot have space before option and arg */

static const BRIMOption brim_options[] = {
    { "h", BRIM_OPTION_HELP, 0 },
    { "-help", BRIM_OPTION_HELP, 0 },
    { "?", BRIM_OPTION_HELP, 0 },
    { "hh", BRIM_OPTION_HELP2, 0 },
    { "v", BRIM_OPTION_v, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "-version", BRIM_OPTION_v, 0 }, /* handle as verbose, also prints version*/
    { "I", BRIM_OPTION_I, BRIM_OPTION_HAS_ARG },
    { "D", BRIM_OPTION_D, BRIM_OPTION_HAS_ARG },
    { "U", BRIM_OPTION_U, BRIM_OPTION_HAS_ARG },
    { "P", BRIM_OPTION_P, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "L", BRIM_OPTION_L, BRIM_OPTION_HAS_ARG },
    { "B", BRIM_OPTION_B, BRIM_OPTION_HAS_ARG },
    { "l", BRIM_OPTION_l, BRIM_OPTION_HAS_ARG },
    { "bench", BRIM_OPTION_bench, 0 },
#ifdef CONFIG_BRIM_BACKTRACE
    { "bt", BRIM_OPTION_bt, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
#endif
#ifdef CONFIG_BRIM_BCHECK
    { "b", BRIM_OPTION_b, 0 },
#endif
    { "g", BRIM_OPTION_g, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
#ifdef BRIM_TARGET_MACHO
    { "compatibility_version", BRIM_OPTION_compatibility_version, BRIM_OPTION_HAS_ARG },
    { "current_version", BRIM_OPTION_current_version, BRIM_OPTION_HAS_ARG },
    { "dynamiclib", BRIM_OPTION_dynamiclib, 0 },
    { "flat_namespace", BRIM_OPTION_flat_namespace, 0 },
    { "install_name", BRIM_OPTION_install_name, BRIM_OPTION_HAS_ARG },
    { "two_levelnamespace", BRIM_OPTION_two_levelnamespace, 0 },
    { "undefined", BRIM_OPTION_undefined, BRIM_OPTION_HAS_ARG },
#endif
    { "c", BRIM_OPTION_c, 0 },
    { "dumpmachine", BRIM_OPTION_dumpmachine, 0},
    { "dumpversion", BRIM_OPTION_dumpversion, 0},
    { "d", BRIM_OPTION_d, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "static", BRIM_OPTION_static, 0 },
    { "std", BRIM_OPTION_std, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "shared", BRIM_OPTION_shared, 0 },
    { "soname", BRIM_OPTION_soname, BRIM_OPTION_HAS_ARG },
    { "o", BRIM_OPTION_o, BRIM_OPTION_HAS_ARG },
    { "pthread", BRIM_OPTION_pthread, 0},
    { "run", BRIM_OPTION_run, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "rstdin", BRIM_OPTION_rstdin, BRIM_OPTION_HAS_ARG },
    { "rdynamic", BRIM_OPTION_rdynamic, 0 },
    { "r", BRIM_OPTION_r, 0 },
    { "Wl,", BRIM_OPTION_Wl, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "Wp,", BRIM_OPTION_Wp, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "W", BRIM_OPTION_W, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "O", BRIM_OPTION_O, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
#ifdef BRIM_TARGET_ARM
    { "mfloat-abi", BRIM_OPTION_mfloat_abi, BRIM_OPTION_HAS_ARG },
#endif
    { "m", BRIM_OPTION_m, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "f", BRIM_OPTION_f, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "isystem", BRIM_OPTION_isystem, BRIM_OPTION_HAS_ARG },
    { "include", BRIM_OPTION_include, BRIM_OPTION_HAS_ARG },
    { "nostdinc", BRIM_OPTION_nostdinc, 0 },
    { "nostdlib", BRIM_OPTION_nostdlib, 0 },
    { "print-search-dirs", BRIM_OPTION_print_search_dirs, 0 },
    { "w", BRIM_OPTION_w, 0 },
    { "E", BRIM_OPTION_E, 0},
    { "M", BRIM_OPTION_M, 0},
    { "MM", BRIM_OPTION_MM, 0},
    { "MD", BRIM_OPTION_MD, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "MMD", BRIM_OPTION_MMD, BRIM_OPTION_HAS_ARG | BRIM_OPTION_NOSEP },
    { "MF", BRIM_OPTION_MF, BRIM_OPTION_HAS_ARG },
    { "MP", BRIM_OPTION_MP, 0},
    { "x", BRIM_OPTION_x, BRIM_OPTION_HAS_ARG },
    /* brimtools */
    { "ar", BRIM_OPTION_ar, 0},
#ifdef BRIM_TARGET_PE
    { "impdef", BRIM_OPTION_impdef, 0},
#endif
    /* ignored (silently, except after -Wunsupported) */
    { "arch", 0, BRIM_OPTION_HAS_ARG},
    { "C", 0, 0 },
    { "-param", 0, BRIM_OPTION_HAS_ARG },
    { "pedantic", 0, 0 },
    { "pie", 0, 0 },
    { "no-pie", 0, 0 },
    { "pipe", 0, 0 },
    { "s", 0, 0 },
    { "traditional", 0, 0 },
    { NULL, 0, 0 },
};

typedef struct FlagDef {
    uint16_t offset;
    uint16_t flags;
    const char *name;
} FlagDef;

#define WD_ALL    0x0001 /* warning is activated when using -Wall */
#define FD_INVERT 0x0002 /* invert value before storing */

static const FlagDef options_W[] = {
    { offsetof(BRIMState, warn_all), WD_ALL, "all" },
    { offsetof(BRIMState, warn_error), 0, "error" },
    { offsetof(BRIMState, warn_write_strings), 0, "write-strings" },
    { offsetof(BRIMState, warn_unsupported), 0, "unsupported" },
    { offsetof(BRIMState, warn_implicit_function_declaration), WD_ALL, "implicit-function-declaration" },
    { offsetof(BRIMState, warn_discarded_qualifiers), WD_ALL, "discarded-qualifiers" },
    { 0, 0, NULL }
};

static const FlagDef options_f[] = {
    { offsetof(BRIMState, char_is_unsigned), 0, "unsigned-char" },
    { offsetof(BRIMState, char_is_unsigned), FD_INVERT, "signed-char" },
    { offsetof(BRIMState, nocommon), FD_INVERT, "common" },
    { offsetof(BRIMState, leading_underscore), 0, "leading-underscore" },
    { offsetof(BRIMState, ms_extensions), 0, "ms-extensions" },
    { offsetof(BRIMState, dollars_in_identifiers), 0, "dollars-in-identifiers" },
    { offsetof(BRIMState, test_coverage), 0, "test-coverage" },
    { offsetof(BRIMState, reverse_funcargs), 0, "reverse-funcargs" },
    { offsetof(BRIMState, gnu89_inline), 0, "gnu89-inline" },
    { offsetof(BRIMState, unwind_tables), 0, "asynchronous-unwind-tables" },
    { offsetof(BRIMState, unsafe), FD_INVERT, "safe" },
    { 0, 0, NULL }
};

static const FlagDef options_m[] = {
    { offsetof(BRIMState, ms_bitfields), 0, "ms-bitfields" },
#ifdef BRIM_TARGET_X86_64
    { offsetof(BRIMState, nosse), FD_INVERT, "sse" },
#endif
    { 0, 0, NULL }
};

static int set_flag(BRIMState *s, const FlagDef *flags, const char *name)
{
    int value, mask, ret;
    const FlagDef *p;
    const char *r;
    unsigned char *f;

    r = name, value = !strstart("no-", &r), mask = 0;

    /* when called with options_W, look for -W[no-]error=<option> */
    if ((flags->flags & WD_ALL) && strstart("error=", &r))
        value = value ? WARN_ON|WARN_ERR : WARN_NOE, mask = WARN_ON;

    for (ret = -1, p = flags; p->name; ++p) {
        if (ret) {
            if (strcmp(r, p->name))
                continue;
        } else {
            if (0 == (p->flags & WD_ALL))
                continue;
        }

        f = (unsigned char *)s + p->offset;
        *f = (*f & mask) | (value ^ !!(p->flags & FD_INVERT));

        if (ret) {
            ret = 0;
            if (strcmp(r, "all"))
                break;
        }
    }
    return ret;
}

static const char dumpmachine_str[] =
/* this is a best guess, please refine as necessary */
#ifdef BRIM_TARGET_I386
    "i386-pc"
#elif defined BRIM_TARGET_X86_64
    "x86_64-pc"
#elif defined BRIM_TARGET_C67
    "c67"
#elif defined BRIM_TARGET_ARM
    "arm"
#elif defined BRIM_TARGET_ARM64
    "aarch64"
#elif defined BRIM_TARGET_RISCV64
    "riscv64"
#endif
    "-"
#ifdef BRIM_TARGET_PE
    "mingw32"
#elif defined(BRIM_TARGET_MACHO)
    "apple-darwin"
#elif TARGETOS_FreeBSD || TARGETOS_FreeBSD_kernel
    "freebsd"
#elif TARGETOS_OpenBSD
    "openbsd"
#elif TARGETOS_NetBSD
    "netbsd"
#elif CONFIG_BRIM_MUSL
    "linux-musl"
#else
    "linux-gnu"
#endif
;

#if defined BRIM_TARGET_MACHO
static uint32_t parse_version(BRIMState *s1, const char *version)
{
    uint32_t a = 0;
    uint32_t b = 0;
    uint32_t c = 0;
    char* last;

    a = strtoul(version, &last, 10);
    if (*last == '.') {
        b = strtoul(&last[1], &last, 10);
        if (*last == '.')
             c = strtoul(&last[1], &last, 10);
    }
    if (*last || a > 0xffff || b > 0xff || c > 0xff)
        brim_error_noabort("version a.b.c not correct: %s", version);
    return (a << 16) | (b << 8) | c;
}
#endif

/* insert args from 'p' (separated by sep or ' ') into argv at position 'optind' */
static void insert_args(BRIMState *s1, char ***pargv, int *pargc, int optind, const char *p, int sep)
{
    int argc = 0;
    char **argv = NULL;
    int i;
    for (i = 0; i < *pargc; ++i)
        if (i == optind)
            dynarray_split(&argv, &argc, p, sep);
        else
            dynarray_add(&argv, &argc, brim_strdup((*pargv)[i]));
    dynarray_reset(&s1->argv, &s1->argc);
    *pargc = s1->argc = argc;
    *pargv = s1->argv = argv;
}

static void args_parser_add_file(BRIMState *s, const char* filename, int filetype)
{
    struct filespec *f = brim_malloc(sizeof *f + strlen(filename));
    f->type = filetype;
    strcpy(f->name, filename);
    dynarray_add(&s->files, &s->nb_files, f);
    if (filetype & AFF_TYPE_LIB)
        ++s->nb_libraries;
}

/* using * to argc/argv to let "brim -ar" benefit from @listfile expansion */
PUB_FUNC int brim_parse_args(BRIMState *s, int *pargc, char ***pargv)
{
    BRIMState *s1 = s;
    const BRIMOption *popt;
    const char *optarg, *r;
    const char *run = NULL;
    int optind = 1, empty = 1, x;
    char **argv = *pargv;
    int argc = *pargc;

    s->link_optind = s->link_argc;

    while (optind < argc) {
        r = argv[optind];
        if (r[0] == '@' && r[1] != '\0') { /* read @listfile */
            int fd; char *p;
            fd = open(++r, O_RDONLY | O_BINARY);
            if (fd < 0)
                return brim_error_noabort("listfile '%s' not found", r);
            p = brim_load_text(fd);
            insert_args(s1, &argv, &argc, optind, p, 0);
            close(fd), brim_free(p);
            continue;
        }
        optind++;
        if (r[0] != '-' || r[1] == '\0') { /* file or '-' (stdin) */
            args_parser_add_file(s, r, s->filetype);
            empty = 0;
        dorun:
            if (run)
                break;
            continue;
        }
        /* Also allow "brim <files...> -run -- <args...>" */
        if (r[1] == '-' && r[2] == '\0')
            goto dorun;

        /* find option in table */
        for(popt = brim_options; ; ++popt) {
            const char *p1 = popt->name;
            const char *r1 = r + 1;
            if (p1 == NULL)
                return brim_error_noabort("invalid option -- '%s'", r);
            if (!strstart(p1, &r1))
                continue;
            optarg = r1;
            if (popt->flags & BRIM_OPTION_HAS_ARG) {
                if (*r1 == '\0' && !(popt->flags & BRIM_OPTION_NOSEP)) {
                    if (optind >= argc)
                        return brim_error_noabort("argument to '%s' is missing", r);
                    optarg = argv[optind++];
                }
            } else if (*r1 != '\0')
                continue;
            break;
        }

        switch(popt->index) {
        case BRIM_OPTION_I:
            brim_add_include_path(s, optarg);
            break;
        case BRIM_OPTION_D:
            brim_define_symbol(s, optarg, NULL);
            break;
        case BRIM_OPTION_U:
            brim_undefine_symbol(s, optarg);
            break;
        case BRIM_OPTION_L:
            brim_add_library_path(s, optarg);
            break;
        case BRIM_OPTION_B:
            /* set brim utilities path (mainly for brim development) */
            brim_set_lib_path(s, optarg);
            continue;
        case BRIM_OPTION_l:
            args_parser_add_file(s, optarg, AFF_TYPE_LIB | (s->filetype & ~AFF_TYPE_MASK));
            break;
        case BRIM_OPTION_pthread:
            s->option_pthread = 1;
            break;
        case BRIM_OPTION_bench:
            s->do_bench = 1;
            break;
#ifdef CONFIG_BRIM_BACKTRACE
        case BRIM_OPTION_bt:
            s->rt_num_callers = atoi(optarg); /* zero = default (6) */
            goto enable_backtrace;
        enable_backtrace:
            s->do_backtrace = 1;
            if (0 == s->do_debug)
                s->do_debug = 1;
	    s->dwarf = CONFIG_DWARF_VERSION;
            break;
#ifdef CONFIG_BRIM_BCHECK
        case BRIM_OPTION_b:
            s->do_bounds_check = 1;
            goto enable_backtrace;
#endif
#endif
        case BRIM_OPTION_g:
            s->do_debug = 2;
            s->dwarf = CONFIG_DWARF_VERSION;
        g_redo:
            if (strstart("dwarf", &optarg)) {
                s->dwarf = (*optarg) ? (0 - atoi(optarg)) : DEFAULT_DWARF_VERSION;
            } else if (0 == strcmp("stabs", optarg)) {
                s->dwarf = 0;
            } else if (isnum(*optarg)) {
                x = *optarg++ - '0';
                /* -g0 = no info, -g1 = lines/functions only, -g2 = full info */
                s->do_debug = x > 2 ? 2 : x == 0 && s->do_backtrace ? 1 : x;
                goto g_redo;
#ifdef BRIM_TARGET_PE
            } else if (0 == strcmp(".pdb", optarg)) {
                s->dwarf = 5, s->do_debug |= 16;
#endif
            }
            break;
        case BRIM_OPTION_c:
            x = BRIM_OUTPUT_OBJ;
        set_output_type:
            if (s->output_type)
                brim_warning("-%s: overriding compiler action already specified", popt->name);
            s->output_type = x;
            break;
        case BRIM_OPTION_d:
            if (*optarg == 'D')
                s->dflag = 3;
            else if (*optarg == 'M')
                s->dflag = 7;
            else if (*optarg == 't')
                s->dflag = 16;
            else if (isnum(*optarg))
                g_debug |= atoi(optarg);
            else
                goto unsupported_option;
            break;
        case BRIM_OPTION_static:
            s->static_link = 1;
            break;
        case BRIM_OPTION_std:
            if (strcmp(optarg, "=c11") == 0 || strcmp(optarg, "=gnu11") == 0)
                s->cversion = 201112;
            break;
        case BRIM_OPTION_shared:
            x = BRIM_OUTPUT_DLL;
            goto set_output_type;
        case BRIM_OPTION_soname:
            brim_set_str(&s->soname, optarg);
            break;
        case BRIM_OPTION_o:
            if (s->outfile) {
                brim_warning("multiple -o option");
            }
            brim_set_str(&s->outfile, optarg);
            break;
        case BRIM_OPTION_r:
            /* generate a .o merging several output files */
            s->option_r = 1;
            x = BRIM_OUTPUT_OBJ;
            goto set_output_type;
        case BRIM_OPTION_isystem:
            brim_add_sysinclude_path(s, optarg);
            break;
        case BRIM_OPTION_include:
            cstr_printf(&s->cmdline_incl, "#include \"%s\"\n", optarg);
            break;
        case BRIM_OPTION_nostdinc:
            s->nostdinc = 1;
            break;
        case BRIM_OPTION_nostdlib:
            s->nostdlib = 1;
            break;
        case BRIM_OPTION_run:
#ifdef BRIM_IS_NATIVE
            /* When from script "#!/usr/bin/brim -run <options>",
               argv[1] is "-run <options>" and argv[2] is <script-name> */
            run = optarg;
            x = BRIM_OUTPUT_MEMORY;
            goto set_output_type;
#else
            return brim_error_noabort("-run is not available in a cross compiler");
#endif
#ifdef BRIM_IS_NATIVE
        case BRIM_OPTION_rstdin:
            /* custom stdin for run_main */
            s->run_stdin = optarg;
            break;
#endif
        case BRIM_OPTION_v:
            do ++s->verbose; while (*optarg++ == 'v');
            continue;
        case BRIM_OPTION_f:
            if (set_flag(s, options_f, optarg) < 0)
                goto unsupported_option;
            break;
#ifdef BRIM_TARGET_ARM
        case BRIM_OPTION_mfloat_abi:
            /* brim doesn't support soft float yet */
            if (!strcmp(optarg, "softfp")) {
                s->float_abi = ARM_SOFTFP_FLOAT;
            } else if (!strcmp(optarg, "hard"))
                s->float_abi = ARM_HARD_FLOAT;
            else
                return brim_error_noabort("unsupported float abi '%s'", optarg);
            continue;
#endif
        case BRIM_OPTION_m:
            if (set_flag(s, options_m, optarg) < 0) {
                if (x = atoi(optarg), x != 32 && x != 64)
                    goto unsupported_option;
                if (PTR_SIZE != x/8)
                    return x;
                continue;
            }
            break;
        case BRIM_OPTION_W:
            if (optarg[0] && set_flag(s, options_W, optarg) < 0)
                goto unsupported_option;
            break;
        case BRIM_OPTION_w:
            s->warn_none = 1;
            break;
        case BRIM_OPTION_rdynamic:
            s->rdynamic = 1;
            break;
        case BRIM_OPTION_Wl:
            if (brim_set_linker(s, optarg) < 0)
                return -1;
            break;
        case BRIM_OPTION_Wp:
            if (argv[0]) /* not with brim_set_options() */
                insert_args(s, &argv, &argc, --optind, optarg, ',');
            break;
        case BRIM_OPTION_E:
            x = BRIM_OUTPUT_PREPROCESS;
            goto set_output_type;
        case BRIM_OPTION_P:
            s->Pflag = atoi(optarg) + 1;
            break;

        case BRIM_OPTION_M:
            s->include_sys_deps = 1;
            // fall through
        case BRIM_OPTION_MM:
            s->just_deps = 1;
            s->gen_deps = 1;
            if (!s->deps_outfile)
                brim_set_str(&s->deps_outfile, "-");
            break;
        case BRIM_OPTION_MD:
            s->include_sys_deps = 1;
            // fall through
        case BRIM_OPTION_MMD:
            s->gen_deps = 1;
            /* usually, only "-MMD" is used */
            /* but the Linux Kernel uses "-MMD,depfile" */
            if (*optarg != ',')
                break;
            ++optarg;
            // fall through
        case BRIM_OPTION_MF:
            brim_set_str(&s->deps_outfile, optarg);
            break;
        case BRIM_OPTION_MP:
            s->gen_phony_deps = 1;
            break;

        case BRIM_OPTION_dumpmachine:
            printf("%s\n", dumpmachine_str);
            exit(0);
        case BRIM_OPTION_dumpversion:
            printf ("%s\n", BRIM_VERSION);
            exit(0);

        case BRIM_OPTION_x:
            x = 0;
            if (*optarg == 'c')
                x = AFF_TYPE_C;
            else if (*optarg == 'a')
                x = AFF_TYPE_ASMPP;
            else if (*optarg == 'b')
                x = AFF_TYPE_BIN;
            else if (*optarg == 'n')
                x = AFF_TYPE_NONE;
            else
                brim_warning("unsupported language '%s'", optarg);
            s->filetype = x | (s->filetype & ~AFF_TYPE_MASK);
            break;
        case BRIM_OPTION_O:
            s->optimize = isnum(optarg[0]) ? optarg[0]-'0' : 1 /* -O -Os */;
            break;
#if defined BRIM_TARGET_MACHO
        case BRIM_OPTION_dynamiclib:
            x = BRIM_OUTPUT_DLL;
            goto set_output_type;
        case BRIM_OPTION_flat_namespace:
	     break;
        case BRIM_OPTION_two_levelnamespace:
	     break;
        case BRIM_OPTION_undefined:
	     break;
        case BRIM_OPTION_install_name:
	    brim_set_str(&s->install_name, optarg);
            break;
        case BRIM_OPTION_compatibility_version:
	    s->compatibility_version = parse_version(s, optarg);
            break;
        case BRIM_OPTION_current_version:
	    s->current_version = parse_version(s, optarg);;
            break;
#endif
        case BRIM_OPTION_HELP:
            x = OPT_HELP;
            goto extra_action;
        case BRIM_OPTION_HELP2:
            x = OPT_HELP2;
            goto extra_action;
        case BRIM_OPTION_print_search_dirs:
            x = OPT_PRINT_DIRS;
            goto extra_action;
        case BRIM_OPTION_impdef:
            x = OPT_IMPDEF;
            goto extra_action;
        case BRIM_OPTION_ar:
            x = OPT_AR;
        extra_action:
            if (NULL == argv[0]) /* from brim_set_options() */
                return -1;
            if (!empty && x)
                return brim_error_noabort("cannot parse %s here", r);
            --optind;
            *pargc = argc - optind;
            *pargv = argv + optind;
            return x;
        default:
unsupported_option:
            brim_warning_c(warn_unsupported)("unsupported option '%s'", r);
            break;
        }
        empty = 0;
    }
    if (s->link_optind < s->link_argc)
        return brim_error_noabort("argument to '-Wl,%s' is missing", s->link_argv[s->link_optind]);
    if (run) {
        if (*run && brim_set_options(s, run) < 0)
            return -1;
        x = 0, r = 0;
        goto extra_action;
    }
    if (!empty)
        return 0;
    if (s->verbose == 2)
        return OPT_PRINT_DIRS;
    if (s->verbose)
        return OPT_V;
    return OPT_HELP;
}

LIBBRIMAPI int brim_set_options(BRIMState *s, const char *r)
{
    char **argv = NULL;
    int argc = 0, ret;
    dynarray_add(&argv, &argc, 0);
    dynarray_split(&argv, &argc, r, 0);
    ret = brim_parse_args(s, &argc, &argv);
    dynarray_reset(&argv, &argc);
    return ret;
}

PUB_FUNC void brim_print_stats(BRIMState *s1, unsigned total_time)
{
    if (!total_time)
        total_time = 1;
    fprintf(stderr, "# %d idents, %d lines, %u bytes\n"
                    "# %0.3f s, %u lines/s, %0.1f MB/s\n",
           total_idents, total_lines, total_bytes,
           (double)total_time/1000,
           (unsigned)total_lines*1000/total_time,
           (double)total_bytes/1000/total_time);
    fprintf(stderr, "# text %u, data.rw %u, data.ro %u, bss %u bytes\n",
           s1->total_output[0],
           s1->total_output[1],
           s1->total_output[2],
           s1->total_output[3]
           );
#ifdef MEM_DEBUG
    fprintf(stderr, "# memory usage");
#ifdef BRIM_IS_NATIVE
    if (s1->run_size) {
        Section *s = s1->symtab;
        unsigned ms = s->data_offset + s->link->data_offset + s->hash->data_offset;
        unsigned rs = s1->run_size;
        fprintf(stderr, ": %d to run, %d symbols, %d other,",
            rs, ms, mem_cur_size - rs - ms);
    }
#endif
    fprintf(stderr, " %d max (bytes)\n", mem_max_size);
#endif
}
