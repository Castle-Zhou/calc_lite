#include "test.h"

#include <util/tree.h>

static int freed;

static void countFree(void *payload) {
    (void)payload;
    freed++;
}

static char visited[16];
static int  visitedLen;

static int recordVisit(void *payload, int depth, void *ctx) {
    (void)ctx;
    if (visitedLen < (int)sizeof visited - 1) {
        visited[visitedLen++] = *(char *)payload;
    }
    CHECK(depth == 0 || depth == 1);
    return 0;
}

static void testShape(void) {
    CalcError err = { 0 };

    Tree *a = treeCreate("a", 0, &err);
    Tree *b = treeCreate("b", 0, &err);
    Tree *root = treeCreate("r", 2, &err);
    CHECK(a && b && root);
    if (!a || !b || !root) {
        treeDestroy(a, NULL);
        treeDestroy(b, NULL);
        treeDestroy(root, NULL);
        return;
    }

    treeSetChild(root, 0, a);
    treeSetChild(root, 1, b);

    CHECK(treeArity(root) == 2);
    CHECK_STR((char *)treePayload(root), "r");
    CHECK_STR((char *)treePayload(a), "a");
    CHECK(treeChild(root, 0) == a);
    CHECK(treeChild(root, 1) == b);
    CHECK(treeHeight(root) == 2);

    treeDestroy(root, NULL);
}

static void testPreOrder(void) {
    CalcError err = { 0 };

    Tree *a = treeCreate("a", 0, &err);
    Tree *b = treeCreate("b", 0, &err);
    Tree *root = treeCreate("r", 2, &err);
    CHECK(a && b && root);
    if (!a || !b || !root) {
        treeDestroy(a, NULL);
        treeDestroy(b, NULL);
        treeDestroy(root, NULL);
        return;
    }

    treeSetChild(root, 0, a);
    treeSetChild(root, 1, b);

    visitedLen = 0;
    CHECK(treePreOrder(root, recordVisit, NULL) == 0);
    CHECK(visitedLen == 3);
    CHECK(visited[0] == 'r');
    CHECK(visited[1] == 'a');
    CHECK(visited[2] == 'b');

    treeDestroy(root, NULL);
}

static void testDestroy(void) {
    CalcError err = { 0 };

    Tree *root = treeCreate("r", 2, &err);
    Tree *a = treeCreate("a", 0, &err);
    Tree *b = treeCreate("b", 0, &err);
    CHECK(root && a && b);
    if (!root || !a || !b) {
        treeDestroy(root, NULL);
        treeDestroy(a, NULL);
        treeDestroy(b, NULL);
        return;
    }

    treeSetChild(root, 0, a);
    treeSetChild(root, 1, b);

    freed = 0;
    treeDestroy(root, countFree);
    CHECK(freed == 3);
}

static void testInvalidArity(void) {
    CalcError err = { 0 };
    Tree *tree = treeCreate(NULL, -1, &err);
    CHECK(tree == NULL);
    CHECK(err.kind == ERR_INVALID_ARITY);
}

int main(void) {
    testShape();
    testPreOrder();
    testDestroy();
    testInvalidArity();
    return calcTestReport("test_tree");
}
