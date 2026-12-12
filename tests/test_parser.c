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

static ASTNode *opChild(const ASTNode *node, int index) {
    if (!node || node->kind != AST_KIND_OPERATOR) return NULL;
    if (index < 0 || index >= node->as.op.arity) return NULL;
    return node->as.op.children[index];
}

static void checkNumber(const ASTNode *node, const char *want) {
    CHECK(node != NULL);
    if (!node) return;

    CHECK(node->kind == AST_KIND_NUMBER);
    if (node->kind != AST_KIND_NUMBER) return;

    CalcError err = { 0 };
    char *got = format(node->as.num, &err);
    CHECK_STR(got, want);
    free(got);
}

static void checkOperator(const ASTNode *node, OpFn fn, int arity) {
    CHECK(node != NULL);
    if (!node) return;

    CHECK(node->kind == AST_KIND_OPERATOR);
    if (node->kind != AST_KIND_OPERATOR) return;

    CHECK(node->as.op.fn == fn);
    CHECK(node->as.op.arity == arity);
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

static void testParentheses(void) {
    ASTNode *root = parseString("((1))");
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
}

int main(void) {
    testPrecedence();
    testAssociativity();
    testPrefix();
    testParentheses();
    testErrors();
    return calcTestReport("test_parser");
}
