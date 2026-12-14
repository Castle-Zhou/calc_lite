#include <stddef.h>

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/lexer.h>
#include <calc/parser.h>
#include <calc/ast.h>
#include <calc/eval.h>
#include <calc.h>

CalcNum *calculate(const char *expr, CalcError *err) {
    return calculateWithPrec(expr, BIGFLOAT_DEFAULT_PREC, err);
}

CalcNum *calculateWithPrec(const char *expr, uint32_t floatPrec, CalcError *err) {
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

    ASTNode *astHead = parseWithPrec(lexNodes, floatPrec, err);
    freeLexerNode(lexNodes);
    if (!astHead) {
        return NULL;
    }

    CalcNum *res = evaluate(astHead, err);
    freeASTNode(astHead);
    return res;
}
