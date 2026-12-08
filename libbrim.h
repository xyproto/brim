#ifndef LIBBRIM_H
#define LIBBRIM_H

#ifndef LIBBRIMAPI
#define LIBBRIMAPI
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*****************************/
/* set custom allocator for all allocations (optional), NULL for default. */
typedef void *BRIMReallocFunc(void *ptr, unsigned long size);
LIBBRIMAPI void brim_set_realloc(BRIMReallocFunc *my_realloc);

/*****************************/
typedef struct BRIMState BRIMState;

/* create a new BRIM compilation context */
LIBBRIMAPI BRIMState *brim_new(void);

/* free a BRIM compilation context */
LIBBRIMAPI void brim_delete(BRIMState *s);

/* set CONFIG_BRIMDIR at runtime */
LIBBRIMAPI void brim_set_lib_path(BRIMState *s, const char *path);

/* set error/warning callback (optional) */
typedef void BRIMErrorFunc(void *opaque, const char *msg);
LIBBRIMAPI void brim_set_error_func(BRIMState *s, void *error_opaque,
                                    BRIMErrorFunc *error_func);

/* set options as from command line (multiple supported) */
LIBBRIMAPI int brim_set_options(BRIMState *s, const char *str);

/*****************************/
/* preprocessor */

/* add include path */
LIBBRIMAPI int brim_add_include_path(BRIMState *s, const char *pathname);

/* add in system include path */
LIBBRIMAPI int brim_add_sysinclude_path(BRIMState *s, const char *pathname);

/* define preprocessor symbol 'sym'. value can be NULL, sym can be "sym=val" */
LIBBRIMAPI void brim_define_symbol(BRIMState *s, const char *sym,
                                   const char *value);

/* undefine preprocess symbol 'sym' */
LIBBRIMAPI void brim_undefine_symbol(BRIMState *s, const char *sym);

/*****************************/
/* compiling */

/* add a file (C file, dll, object, library, ld script). Return -1 if error. */
LIBBRIMAPI int brim_add_file(BRIMState *s, const char *filename);

/* compile a string containing a C source. Return -1 if error. */
LIBBRIMAPI int brim_compile_string(BRIMState *s, const char *buf);

/* Tip: to have more specific errors/warnings from brim_compile_string(),
   you can prefix the string with "#line <num> \"<filename>\"\n" */

/*****************************/
/* linking commands */

/* set output type. MUST BE CALLED before any compilation */
LIBBRIMAPI int brim_set_output_type(BRIMState *s, int output_type);
#define BRIM_OUTPUT_MEMORY 1     /* output will be run in memory */
#define BRIM_OUTPUT_EXE 2        /* executable file */
#define BRIM_OUTPUT_DLL 4        /* dynamic library */
#define BRIM_OUTPUT_OBJ 3        /* object file */
#define BRIM_OUTPUT_PREPROCESS 5 /* only preprocess */

/* equivalent to -Lpath option */
LIBBRIMAPI int brim_add_library_path(BRIMState *s, const char *pathname);

/* the library name is the same as the argument of the '-l' option */
LIBBRIMAPI int brim_add_library(BRIMState *s, const char *libraryname);

/* add a symbol to the compiled program */
LIBBRIMAPI int brim_add_symbol(BRIMState *s, const char *name, const void *val);

/* output an executable, library or object file. DO NOT call
   brim_relocate() before. */
LIBBRIMAPI int brim_output_file(BRIMState *s, const char *filename);

/* link and run main() function and return its value. DO NOT call
   brim_relocate() before. */
LIBBRIMAPI int brim_run(BRIMState *s, int argc, char **argv);

/* do all relocations (needed before using brim_get_symbol()) */
LIBBRIMAPI int brim_relocate(BRIMState *s1);

/* return symbol value or NULL if not found */
LIBBRIMAPI void *brim_get_symbol(BRIMState *s, const char *name);

/* list all (global) symbols and their values via 'symbol_cb()' */
LIBBRIMAPI void brim_list_symbols(BRIMState *s, void *ctx,
                                  void (*symbol_cb)(void *ctx, const char *name,
                                                    const void *val));

/* experimental/advanced section (see libbrim_test_mt.c for an example) */

/* catch runtime exceptions (optionally limit backtraces at top_func),
   when using brim_set_options("-bt") and when not using brim_run() */
LIBBRIMAPI void *_brim_setjmp(BRIMState *s1, void *jmp_buf, void *top_func,
                              void *longjmp);
#define brim_setjmp(s1, jb, f) setjmp(_brim_setjmp(s1, jb, f, longjmp))

/* custom error printer for runtime exceptions. Returning 0 stops backtrace */
typedef int BRIMBtFunc(void *udata, void *pc, const char *file, int line,
                       const char *func, const char *msg);
LIBBRIMAPI void brim_set_backtrace_func(BRIMState *s1, void *userdata,
                                        BRIMBtFunc *);

#ifdef __cplusplus
}
#endif

#endif
