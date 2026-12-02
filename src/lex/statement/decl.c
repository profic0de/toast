#include "statement.h"

void check_if_declarable(tok_t* tok) {
    file_t* file = tok->file;
    char* msg = "This identifier is already being used";
    if (tok->type==ident||tok->type==type_ident||tok->type==func_ident) return;
    if (tok->type==var_ident) {
        tok_t** tstack = file->tstack;
        if (!tstack||!(size_t)tstack[1]) lexer_error(tok, msg);
        size_t i = (size_t)tstack[1];
    // checking if anything with this name is declared in the current stack frame
        tok_t* t; while (i--) {
            t = tstack[i+2];
            if (t->type==var_decl&&!strncmp(t->start, tok->start, min(t->len, tok->len))) break;
            if (t->type==func_decl&&!strncmp(t->start, tok->start, min(t->len, tok->len))) break;
            if (t->type==sfs) break;
        } if (t->type!=sfs) lexer_error(tok, msg);
    }
}

void cpy_all(tok_t* dest, tok_t* src) {
    tok_t** contents = dest->contents;
    bool solid = dest->solid;
    memcpy(dest, src, sizeof(tok_t));
    dest->contents = contents;
    dest->solid = solid;
}

tok_t* lex_decl(proj_t* proj) {
    // <type> <ident>
    tok_t* type = proj->last_tok, decl = {0}, *tok=lex_ident(proj), *oper;
    check_if_declarable(tok);
    decl.solid = type->solid;
    index_append((void***)&decl.contents, type);
    index_append((void***)&decl.contents, tok);
    cpy_all(&decl, tok);
    decl.type = var_decl;
    // TODO: Also handle function declaration: (decl,..) statement
    if (!(oper=lex_operator(proj))) return rtok(&decl);
    if (oper->type==oper_rbracket_open) {
        index_append((void***)&decl.contents, oper);
        file_t* file = oper->file;
        tok_t* comma = NULL, *param;
        decl.type = func_decl;
        for (;;) {
            // cycle through (param, ..)
            // if (!(tok=lex_decl(proj))) {
            //     index_append((void***)&oper->contents, tok);
            // }
            if (!(comma=lex_operator(proj)))
                lexer_error(oper, "Bracket was never closed");
            if (comma->type==oper_rbracket_close) break;
            if (comma->type!=oper_comma)
                lexer_error(comma, "A comma was expected here");
        } free(comma);
        // only call this if function is actually being declared
        // anonymous functions should not be counted and instead
        // marked as var_decl
        if (file->tstack&&(size_t)file->tstack[1])
            lexer_error(tok, "A function can only be declared in the root scope");

        return rtok(&decl);
    } if (oper->type!=oper_assign)
        return (undo(oper), rtok(&decl));
    // = <val>;
    index_append((void***)&decl.contents, (tok=lex_value(proj)));
    if (!tok) lexer_error(oper, "Empty value cannot be assigned");
    free(oper);
    return rtok(&decl);
}