#include <util/tree.h>

#include <assert.h>
#include <stdlib.h>

struct Tree {
    void *payload;
    int arity;
    int pos;
    Tree **children;
};

Tree *treeCreate(void *payload, int arity, int pos, CalcError *err) {
    if (arity < 0) {
        setError(err, ERR_INVALID_ARITY, ERR_POS_NONE);
        return NULL;
    }

    Tree *tree = malloc(sizeof(Tree));
    if (!tree) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    tree->children = NULL;
    if (arity) {
        tree->children = calloc((size_t)arity, sizeof(Tree *));
        if (!tree->children) {
            free(tree);
            setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
            return NULL;
        }
    }

    tree->payload = payload;
    tree->arity = arity;
    tree->pos = pos;
    return tree;
}

void treeDestroy(Tree *tree, TreeFreeFn freePayload) {
    if (!tree) return;

    for (int i = 0; i < tree->arity; i++) {
        treeDestroy(tree->children[i], freePayload);
    }

    if (tree->payload && freePayload) {
        freePayload(tree->payload);
    }

    free(tree->children);
    free(tree);
}

void *treePayload(const Tree *tree) {
    assert(tree);
    return tree->payload;
}

int treeArity(const Tree *tree) {
    assert(tree);
    return tree->arity;
}

int treePos(const Tree *tree) {
    assert(tree);
    return tree->pos;
}

Tree *treeChild(const Tree *tree, int index) {
    assert(tree);
    assert(index >= 0 && index < tree->arity);
    return tree->children[index];
}

void treeSetChild(Tree *tree, int index, Tree *child) {
    assert(tree && child);
    assert(index >= 0 && index < tree->arity);
    assert(!tree->children[index]);
    tree->children[index] = child;
}

int treeHeight(const Tree *tree) {
    if (!tree) return 0;

    int best = 0;
    for (int i = 0; i < tree->arity; i++) {
        int h = treeHeight(tree->children[i]);
        if (h > best) best = h;
    }

    return best + 1;
}

static int visitPreOrder(const Tree *tree, TreeVisitFn visit, int depth, void *ctx) {
    int stop = visit(tree->payload, depth, ctx);
    if (stop) return stop;

    for (int i = 0; i < tree->arity; i++) {
        if (!tree->children[i]) continue;
        stop = visitPreOrder(tree->children[i], visit, depth + 1, ctx);
        if (stop) return stop;
    }

    return 0;
}

int treePreOrder(const Tree *tree, TreeVisitFn visit, void *ctx) {
    if (!tree) return 0;

    assert(visit);
    return visitPreOrder(tree, visit, 0, ctx);
}
