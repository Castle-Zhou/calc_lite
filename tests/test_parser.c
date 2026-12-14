#include "test.h"

#include <num/calcnum.h>
#include <calc/lexer.h>
#include <calc/parser.h>
#include <calc/ast.h>
#include <util/error.h>

static ASTNode *parseString(const char *s) {
    CalcError err = { 0 };
    LexerNode *tokens = lex(s, &err);
    CHECK(tokens != NULL);
    if (!tokens) return NULL;

    ASTNode *ast = parse(tokens, &err);
    CHECK(ast != NULL);
    freeLexerNode(tokens);
    return ast;
}

static ASTNode *parseStringWithPrec(const char *s, uint32_t prec) {
    CalcError err = { 0 };
    LexerNode *tokens = lex(s, &err);
    CHECK(tokens != NULL);
    if (!tokens) return NULL;

    ASTNode *ast = parseWithPrec(tokens, prec, &err);
    CHECK(ast != NULL);
    freeLexerNode(tokens);
    return ast;
}

static ASTNode *opChild(const ASTNode *node, int index) {
    if (!node || node->kind != AST_KIND_OPERATOR) return NULL;
    if (index < 0 || index >= node->payload.op.arity) return NULL;
    return node->payload.op.children[index];
}

static void checkNumber(const ASTNode *node, const char *want) {
    CHECK(node != NULL);
    if (!node) return;

    CHECK(node->kind == AST_KIND_NUMBER);
    if (node->kind != AST_KIND_NUMBER) return;

    CalcError err = { 0 };
    char *got = format(node->payload.number.num, &err);
    CHECK_STR(got, want);
    free(got);
}

static void checkOperator(const ASTNode *node, OpFn fn, int arity) {
    CHECK(node != NULL);
    if (!node) return;

    CHECK(node->kind == AST_KIND_OPERATOR);
    if (node->kind != AST_KIND_OPERATOR) return;

    CHECK(node->payload.op.fn == fn);
    CHECK(node->payload.op.arity == arity);
}

static void checkParseError(const char *s, int pos) {
    CalcError err = { 0 };
    LexerNode *tokens = lex(s, &err);
    CHECK(tokens != NULL);
    if (!tokens) return;

    ASTNode *ast = parse(tokens, &err);
    CHECK(ast == NULL);
    if (ast) freeASTNode(ast);
    CHECK(err.kind == ERR_SYNTAX);
    CHECK(err.pos == pos);
    freeLexerNode(tokens);
}

static void testPrecedence(void) {
    ASTNode *root = parseString("1+2*3");
    checkOperator(root, opAdd, 2);
    checkNumber(opChild(root, 0), "1");
    checkOperator(opChild(root, 1), opMul, 2);
    checkNumber(opChild(opChild(root, 1), 0), "2");
    checkNumber(opChild(opChild(root, 1), 1), "3");
    freeASTNode(root);

    root = parseString("(1+2)*3");
    checkOperator(root, opMul, 2);
    checkOperator(opChild(root, 0), opAdd, 2);
    checkNumber(opChild(root, 1), "3");
    freeASTNode(root);

    root = parseString("1-2*3");
    checkOperator(root, opSub, 2);
    checkNumber(opChild(root, 0), "1");
    checkOperator(opChild(root, 1), opMul, 2);
    freeASTNode(root);
}

static void testAssociativity(void) {
    ASTNode *root = parseString("1-2-3");
    checkOperator(root, opSub, 2);
    checkOperator(opChild(root, 0), opSub, 2);
    checkNumber(opChild(root, 1), "3");
    freeASTNode(root);

    root = parseString("1+2+3");
    checkOperator(root, opAdd, 2);
    checkOperator(opChild(root, 0), opAdd, 2);
    checkNumber(opChild(root, 1), "3");
    freeASTNode(root);

    root = parseString("8/4/2");
    checkOperator(root, opDiv, 2);
    checkOperator(opChild(root, 0), opDiv, 2);
    checkNumber(opChild(root, 1), "2");
    freeASTNode(root);
}

static void testPrefix(void) {
    ASTNode *root = parseString("-1+2");
    checkOperator(root, opAdd, 2);
    checkOperator(opChild(root, 0), opSub, 1);
    checkNumber(opChild(opChild(root, 0), 0), "1");
    checkNumber(opChild(root, 1), "2");
    freeASTNode(root);

    root = parseString("--1");
    checkOperator(root, opSub, 1);
    checkOperator(opChild(root, 0), opSub, 1);
    checkNumber(opChild(opChild(root, 0), 0), "1");
    freeASTNode(root);

    root = parseString("1*-2");
    checkOperator(root, opMul, 2);
    checkNumber(opChild(root, 0), "1");
    checkOperator(opChild(root, 1), opSub, 1);
    freeASTNode(root);

    root = parseString("-(1+2)");
    checkOperator(root, opSub, 1);
    checkOperator(opChild(root, 0), opAdd, 2);
    freeASTNode(root);
}

static void testFloatLiterals(void) {
    ASTNode *root = parseStringWithPrec("1d", 8);
    checkNumber(root, "1d");
    if (root) CHECK(root->payload.number.num->kind == CALC_NUM_FLOAT);
    freeASTNode(root);

    root = parseStringWithPrec("1.5d", 8);
    checkNumber(root, "1.5d");
    freeASTNode(root);

    root = parseStringWithPrec("1e3d", 8);
    checkNumber(root, "1000d");
    freeASTNode(root);

    root = parseStringWithPrec("1 + 2d", 8);
    checkOperator(root, opAdd, 2);
    checkNumber(opChild(root, 0), "1");
    checkNumber(opChild(root, 1), "2d");
    if (opChild(root, 0)) CHECK(opChild(root, 0)->payload.number.num->kind == CALC_NUM_RATIONAL);
    if (opChild(root, 1)) CHECK(opChild(root, 1)->payload.number.num->kind == CALC_NUM_FLOAT);
    freeASTNode(root);
}

static void checkLexError(const char *s, CalcErrorKind kind, int pos) {
    CalcError err = { 0 };
    LexerNode *tokens = lex(s, &err);
    CHECK(tokens == NULL);
    freeLexerNode(tokens);
    CHECK(err.kind == kind);
    CHECK(err.pos == pos);
}

static void testFloatTokens(void) {
    CalcError err = { 0 };
    LexerNode *tokens = lex("1d 2 3e2d 1.5e-2d", &err);
    CHECK(tokens != NULL);
    if (tokens) {
        CHECK(tokens[0].type == TK_FLOAT);
        CHECK_STR(tokens[0].lexeme, "1");
        CHECK(tokens[1].type == TK_NUMBER);
        CHECK_STR(tokens[1].lexeme, "2");
        CHECK(tokens[2].type == TK_FLOAT);
        CHECK_STR(tokens[2].lexeme, "3e2");
        CHECK(tokens[3].type == TK_FLOAT);
        CHECK_STR(tokens[3].lexeme, "1.5e-2");
        CHECK(tokens[4].type == TK_NULL);
    }
    freeLexerNode(tokens);

    checkLexError("1e3", ERR_INVALID_CHARACTER, 1);
    checkLexError("1e", ERR_INVALID_CHARACTER, 1);
    checkLexError("1.5e-2", ERR_INVALID_CHARACTER, 3);
    checkLexError(".", ERR_SYNTAX, 0);
}

static void testPower(void) {
    ASTNode *root = parseString("2^3^2");
    checkOperator(root, opPow, 2);
    checkNumber(opChild(root, 0), "2");
    checkOperator(opChild(root, 1), opPow, 2);
    freeASTNode(root);

    root = parseString("-2^2");
    checkOperator(root, opSub, 1);
    checkOperator(opChild(root, 0), opPow, 2);
    freeASTNode(root);

    root = parseString("2^-2");
    checkOperator(root, opPow, 2);
    checkOperator(opChild(root, 1), opSub, 1);
    freeASTNode(root);

    root = parseString("2*3^2");
    checkOperator(root, opMul, 2);
    checkOperator(opChild(root, 1), opPow, 2);
    freeASTNode(root);
}

static void testParentheses(void) {    ASTNode *root = parseString("((1))");
    checkNumber(root, "1");
    freeASTNode(root);

    root = parseString("(2+3)*(4-1)");
    checkOperator(root, opMul, 2);
    checkOperator(opChild(root, 0), opAdd, 2);
    checkOperator(opChild(root, 1), opSub, 2);
    freeASTNode(root);
}

static void testErrors(void) {
    checkParseError("", 0);
    checkParseError("1+", 2);
    checkParseError("(1+2", 4);
    checkParseError("1 2", 2);
    checkParseError(")", 0);
    checkParseError("(", 1);
    checkParseError("1)", 1);
    checkParseError("1d+", 3);
}

int main(void) {
    testPrecedence();
    testAssociativity();
    testPrefix();
    testPower();
    testFloatLiterals();
    testFloatTokens();
    testParentheses();
    testErrors();
    return calcTestReport("test_parser");
}
