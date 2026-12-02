#include <stddef.h>

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/lexer.h>
#include <calc/parser.h>
#include <calc/ast.h>
#include <calc.h>
#include <util/debug.h>

CalcNum *calculate(const char *expr, CalcError *err) {
    TRACE_IN();
    TRACE_VALUES("expr=%s", expr ? expr : "(null)");
    if (err) {
        *err = (CalcError){ .kind = ERR_NO_ERR, .pos = ERR_POS_NONE };
    }

    if (!expr) {
        setError(err, ERR_NO_OPERAND, ERR_POS_NONE);
        return NULL;
    }

    LexerNode *lexNodes = lex(expr, err);
    if (!lexNodes) {
        return NULL;
    }

    CSTNode *cstHead = parse(lexNodes, err);
    freeLexerNode(lexNodes);
    if (!cstHead) {
        return NULL;
    }

    ASTNode *astHead = buildAST(cstHead, err);
    freeCSTNode(cstHead);
    if (!astHead) {
        return NULL;
    }

    CalcNum *res = evaluate(astHead, err);
    freeASTNode(astHead);
    return res;
}
