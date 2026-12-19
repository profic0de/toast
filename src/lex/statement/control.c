#include "statement.h"

static char kws[256];

__attribute__((constructor))
static void func() {
    uint8_t arr[] = {
        kw_return, func_ident,
    };
    size_t i = sizeof(arr);
    while (i--) kws[arr[i]]++;
}

tok_t* lex_ctrl(proj_t* proj) {
    tok_t expr = {.file=file_top(proj)};
    tok_t* val = lex_ident(proj);
    if (!val||!kws[val->type])
        return (undo(val), NULL);

    

    return rtok(&expr);
}