/*
 * Lexer compatibility stub for old lex functions
 * The original lex.c (1988) calls yyless() which is not in modern libraries
 */

extern int yyleng;
extern char yytext[];

/* yyless() - push back characters to input
 * Minimal stub implementation
 */
int yyless(int n) {
    if (n >= 0 && n < yyleng) {
        yyleng = n;
        yytext[n] = '\0';
    }
    return n;
}

