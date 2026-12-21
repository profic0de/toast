#include "statement.h"

static char kws[256];

__attribute__((constructor))
static void func() {
    uint8_t arr[] = {
        kw_return, kw_if,
    };
    size_t i = sizeof(arr);
    while (i--) kws[arr[i]]++;
}

tok_t* lex_ctrl(proj_t* proj) {
    tok_t ctrl = {.file=file_top(proj)};
    tok_t* val = lex_ident(proj);

    size_t tokens = ctrl.file->tstack?(size_t)ctrl.file->tstack[1]:0;

    if (!val||!kws[val->type])
        return (undo(val), NULL);

    if (!tokens)
        lexer_error(val, "Control expressions are not allowed in root scope");

    index_append((void***)&ctrl.contents, val);

    switch (val->type) {
    case kw_return:
        val = lex_value(proj);
        index_append((void***)&ctrl.contents, val);
        break;
    
    default:
        break;
    }

    return rtok(&ctrl);
}