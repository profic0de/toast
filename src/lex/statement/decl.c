#include "statement.h"


void check_if_declarable(tok_t* tok) {
    char* msg = "This identifier is already being used";
    file_t* file = tok->file;
    if (tok->type==ident) return;
    if (tok->type==type_ident||tok->type==func_ident) {
        tok_t** tstack = file->locals;

        size_t i = tstack?(size_t)tstack[1]:0;
    // checking if anything with this name is declared in the current stack frame
        tok_t* t; while (i--) {
            t = tstack[i+2];
            if (t->type==type_decl&&!strncmp(t->start, tok->start, min(t->len, tok->len))) break;
            if (t->type==func_decl&&!strncmp(t->start, tok->start, min(t->len, tok->len))) break;
        } if (++i) {
            if (tok->type==type_ident)
                lexer_error(tok, msg);

            // TODO: make this fail if it's empty but it's trying to declare a variable
            
            tok_t* declared_at = tstack[i+1];
            tok->declared_at = declared_at;
            size_t i = (size_t)declared_at->contents[0];

            if (declared_at->contents[i+2]->type)
                lexer_error(tok, msg);

        }

    } else if (tok->type==var_ident) {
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
    char* msg = "This identifier is already being used for a function declaration";
    // <type> <ident>
    tok_t* type = lex_type(proj), decl = {0};
    if (!type) return NULL;
    tok_t* tok=lex_ident(proj), *oper;
    if (!tok) lexer_error(type, "An identifier was expected afterwards");
    check_if_declarable(tok);
    decl.solid = type->solid;
    index_append((void***)&decl.contents, type);
    index_append((void***)&decl.contents, tok);
    cpy_all(&decl, tok);
    decl.type = var_decl;
    if (!(oper=lex_operator(proj))) return rtok(&decl);
    if (oper->type==oper_rbracket_open) {
        index_append((void***)&decl.contents, oper);
        file_t* file = oper->file;
        tok_t* comma = NULL, *param;
        decl.type = func_decl;

        size_t i = file->tstack?(size_t)file->tstack[1]:0;
        tok_t* sfst = allocpy(&(tok_t){.type=sfs}, sizeof(tok_t));
        index_append((void***)&file->tstack, sfst);
        for (;;) {
            // cycle through (param, ..)
            if (!(param=lex_decl(proj))&&comma)
                lexer_error(comma?comma:tok, "A parameter was expected");
            index_append((void***)&oper->contents, param);
            index_append((void***)&file->tstack, param);
            free(comma);
            if (!(comma=lex_operator(proj)))
                lexer_error(oper, "Bracket was never closed");
            if (comma->type==oper_rbracket_close) break;
            if (comma->type!=oper_comma)
                lexer_error(comma, "A comma was expected here");
        } free(comma);
        if (type->type==kw_func) {
            if (!(param = lex_statement(proj)))
                lexer_error(tok, "A statement is mandatory to a function declaration");
            index_append((void***)&decl.contents, param);
            if (i) lexer_error(tok, "Functions can only be declared in the root scope");

            if (tok->declared_at&&!tok->declared_at->contents[((size_t)tok->declared_at->contents[0])+2]->type&&!param->type)
                lexer_error(param, "A function's declaration can be only forwarded once");

            while ((param=index_pop((void***)&file->tstack))&&param!=sfst); free(sfst);
            return rtok(&decl);
        }
        while ((param=index_pop((void***)&file->tstack))&&param!=sfst); free(sfst);
        decl.type = var_decl;
        if (!(oper = lex_operator(proj)))
            return rtok(&decl);
        // only call this if function is actually being declared
        // anonymous functions should not be counted and instead
        // marked as var_decl
        // if (file->tstack&&(size_t)file->tstack[1])
        //     lexer_error(tok, "A function can only be declared in the root scope");

        // return rtok(&decl);
    }
    if (tok->declared_at&&tok->declared_at->type==func_decl)
        lexer_error(tok, msg);
    if (oper->type!=oper_assign)
        return (undo(oper), rtok(&decl));
    // = <val>;
    index_append((void***)&decl.contents, (tok=lex_value(proj)));
    if (!tok) lexer_error(oper, "Empty value cannot be assigned");
    free(oper);
    return rtok(&decl);
}