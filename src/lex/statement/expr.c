#include "statement.h"

static char opers[256];

__attribute__((constructor))
static void func() {
    uint8_t arr[] = {
        oper_assign,
    };
    size_t i = sizeof(arr);
    while (i--) opers[arr[i]]++;
}

tok_t* lex_expr(proj_t* proj) {
    tok_t expr = {.type=expression};
    tok_t* val = lex_value(proj);
    
    if (!val) return NULL;
    cpy_all(&expr, val); expr.type = expression;
    index_append((void***)&expr.contents, val);

    tok_t* oper = lex_operator(proj);
    if (!oper||!opers[oper->type]) {
        size_t i = expr.file->tstack?(size_t)expr.file->tstack[1]:0;
        if (i) return undo(oper), rtok(&expr);
        lexer_error(val, "Single expression are not possible in root scope");
    }
    index_append((void***)&expr.contents, oper);
    if (oper) {
        val = lex_value(proj);
        index_append((void***)&expr.contents, val);    
    } if (!val)
        lexer_error(oper, "A value was expected afterwards");

    return rtok(&expr);
}