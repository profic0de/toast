#include "kit.h"

static size_t kws[] = {
    s8("func"), s8("return"),
    s8("var"), s8("let"), s8("type"),
    s8("solid"), s8("sol"), s8("if"),
    s8("u8"), s8("u16"), s8("u32"), s8("u64"),
    s8("i8"), s8("i16"), s8("i32"), s8("i64"),
};

tok_t* lex_ident(proj_t* proj) {
    if (!lex_spaces(proj)) return NULL;
    tok_t tok = {0};
    file_t* file = (tok.file = file_top(proj));
    if (!file) return NULL;
    tok.start      = file->contents.ptr;
    tok.line       = file->contents.newlines;
    tok.line_start = file->contents.line_start;
    tok.type       = ident;
    if (!isalpha(file->contents.ptr[0])&&file->contents.ptr[0]!='_') return NULL;
    while (isalnum(*++file->contents.ptr)||file->contents.ptr[0]=='_');
    tok.len        = file->contents.ptr-tok.start;

    size_t i = sizeof(kws)/8, t=0;
    if (tok.len<=8) {
        memcpy(&t, tok.start, tok.len);
        while (i--) if (kws[i]==t) i=!(tok.type=kw+i+1);
        // debug(tok.type);
        if (tok.type==kw_sol) tok.type=kw_solid;
        if (tok.type>=kw_u8&&tok.type<=kw_i64) tok.type=type;
    }
    if (tok.type!=ident) return rtok(&tok);
    if (file->locals) {
        size_t i = (size_t)file->locals[1];
        while (i--) {
            tok_t* t = file->locals[i+2];
            if (t->len!=tok.len) continue;
            if (t->type==var_decl&&!strncmp(t->start, tok.start, min(t->len, tok.len)))
                tok.type = var_ident;
            else if (t->type==type_decl&&!strncmp(t->start, tok.start, min(t->len, tok.len)))
                tok.type = type_ident;
            else if (t->type==func_decl&&!strncmp(t->start, tok.start, min(t->len, tok.len)))
                tok.type = func_ident;
            tok.declared_at = t;
            if (tok.type!=ident) break;
            tok.declared_at = NULL;
        }
    } if (file->tstack) {
        uint8_t type = tok.type;
        tok.type = ident;
        size_t i = (size_t)file->tstack[1];
        while (i--) {
            tok_t* t = file->tstack[i+2];
            if (t->len!=tok.len) continue;
            if (t->type==var_decl&&!strncmp(t->start, tok.start, min(t->len, tok.len)))
                tok.type = var_ident;
            else if (t->type==func_decl&&!strncmp(t->start, tok.start, min(t->len, tok.len)))
                tok.type = func_ident;
            if (tok.type!=ident) break;
        }
        if (tok.type==ident) tok.type = type;
    }

    return rtok(&tok);
}