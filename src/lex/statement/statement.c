#include "statement.h"

static uint8_t decl[256]; // is this tok_t.type used for var declaration (in: <type> ident)?
__attribute__((constructor))
static void start() {
    uint8_t var_decl[] = {
        type, kw_func, kw_let,
        kw_var, type_ident
    };
    size_t i = sizeof(var_decl);
    while (i--) decl[var_decl[i]]++;
}

tok_t* lex_statement(proj_t* proj) {
    tok_t* statement = NULL;
    if (!lex_spaces(proj)) return NULL;
    char ch = file_top(proj)->contents.ptr[0];

    if (isdigit(ch));
    else if (!(statement=lex_ident(proj))) {
        void lex_block(proj_t* proj);
        proj->last_tok = statement;

        if (!(statement=lex_operator(proj))) return NULL;
        else if (statement->type==oper_semicolon) statement->type=empty;
        else if (statement->type==oper_cbracket_close) return statement;
        else if (statement->type==oper_cbracket_open) lex_block(proj);
        else lexer_error(statement, "no idea what this is for");

        goto ret;
    } undo(statement);
    
    if (lex_decl(proj)) goto ret;
    if (lex_expr(proj)) goto ret;
    if (lex_ctrl(proj)) goto ret;

    if ((statement=lex_ident(proj)))
        lexer_error(statement, "This is an expresion with no impact so please remove it");

    // EOF check
    if (!lex_spaces(proj)) return NULL;

    file_t* file = file_top(proj);
    tok_t error = {
        .file = file,
        .start = file->contents.ptr,
        .line = file->contents.newlines,
        .line_start = file->contents.line_start,
    };

    log("The following error is a compiler's malfunction please report it");
    lexer_error(&error, "EOF was not reached but this was left unparsed");

    return NULL;
ret:
    statement = proj->last_tok;
    size_t i = statement->file->tstack?(size_t)statement->file->tstack[1]:0;
    // debug(i);
    if (i==0) {
        if (!statement->solid) index_append((void***)&file_top(proj)->globals, statement);
        return (index_append((void***)&file_top(proj)->locals, statement),statement);
    } else return (index_append((void***)&file_top(proj)->tstack, statement),statement);
}