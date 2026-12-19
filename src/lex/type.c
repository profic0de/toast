#include "kit.h"

static uint8_t is_type[256];
__attribute__((constructor))
static void start() {
    uint8_t types[] = {
        type, kw_func, kw_let,
        kw_var, type_ident
    };
    size_t i = sizeof(types);
    while (i--) is_type[types[i]]++;
}

// TODO: Make this lex the types (func, u8, u8[,,], func[], ref func[], ) like it does in decl.c
tok_t* lex_type(proj_t* proj) {
    static tok_t* nil; if (!nil)
        nil = allocpy(&(tok_t){.len=6, .start="(nil)"}, sizeof(tok_t));

    if (!lex_spaces(proj)) return NULL;
    tok_t val = {0}, *tok;
    tok_t* tmp = tok=lex_ident(proj);
    if (!tok) return NULL;
    if (tok->type==kw_solid)
        val.solid++, tok=lex_ident(proj);
    else tmp = NULL;
    if (!tok||!is_type[tok->type]) {
        if (val.solid)
            lexer_error(tmp, "a declaration was expected after the solid token");
        return (undo(tok), NULL);
    }
    cpy_all(&val, tok); free(tok);
    tok_t* oper = NULL, *oper1=NULL, *val1 = NULL;
    if (!(oper=lex_operator(proj))) return rtok(&val);

    if (val.type==kw_func&&oper->type==oper_colon) {
        tok = lex_ident(proj);
        index_append((void***)&val.contents, tok);

        free(oper);
        if (!(oper=lex_operator(proj))) return rtok(&val);
    }

    if (oper->type==oper_sbracket_open) {
        // <type> [<val>,..]
        index_append((void***)&val.contents, oper);
        for (;;) {
            index_append((void***)&oper->contents, (val1=lex_value(proj))?val1:nil);
            free(oper1);
            if (!(oper1=lex_operator(proj))) lexer_error(val1?val1:oper, "operator was expected after this token");
            if (oper1->type==oper_comma) continue;
            break;
        }
        if (oper1->type!=oper_sbracket_close) lexer_error(oper, "closing bracket was expected instead");
        free(oper1);
    } else undo(oper);

    free(tmp);
    return rtok(&val);
}
