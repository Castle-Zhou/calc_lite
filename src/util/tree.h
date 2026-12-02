#ifndef UTIL_TREE_H
#define UTIL_TREE_H

#include <util/error.h>

/**
 * Opaque n-ary tree handle. Every child node is itself a Tree, so a subtree
 * is moved into its parent as a whole.
 */
typedef struct Tree Tree;

/**
 * Destructor for the payload stored in a tree node.
 */
typedef void (*TreeFreeFn)(void *payload);

/**
 * Visitor used by treePreOrder.
 * @return Non-zero to stop the traversal.
 */
typedef int (*TreeVisitFn)(void *payload, int depth, void *ctx);

/**
 * Create a tree node with an empty array of arity child slots.
 * @param payload Payload owned by the tree; may be NULL.
 * @param arity Number of child slots; must not be negative.
 * @param pos Source position stored with the node.
 * @param err Receives the error; may be NULL.
 * @return The new tree, or NULL with ERR_INVALID_ARITY or ERR_OUT_OF_MEMORY.
 *     On failure the caller still owns payload.
 */
Tree *treeCreate(void *payload, int arity, int pos, CalcError *err);

/**
 * Destroy a tree and its subtrees, post-order.
 * @param tree Tree to destroy; NULL is ignored.
 * @param freePayload Payload destructor; skipped when NULL or the payload is
 *     NULL.
 */
void treeDestroy(Tree *tree, TreeFreeFn freePayload);

/**
 * Get the payload of a tree node.
 * @param tree Tree to read; must not be NULL.
 * @return The payload, possibly NULL.
 */
void *treePayload(const Tree *tree);

/**
 * Get the number of child slots of a tree node.
 * @param tree Tree to read; must not be NULL.
 * @return The arity the node was created with.
 */
int treeArity(const Tree *tree);

/**
 * Get the source position stored with a tree node.
 * @param tree Tree to read; must not be NULL.
 * @return The position passed to treeCreate.
 */
int treePos(const Tree *tree);

/**
 * Get a child subtree.
 * @param tree Parent tree; must not be NULL.
 * @param index Child index; must be in [0, treeArity(tree)).
 * @return The child, or NULL when the slot has not been filled.
 */
Tree *treeChild(const Tree *tree, int index);

/**
 * Attach a subtree to a parent.
 * @param tree Parent tree; must not be NULL.
 * @param index Child index; must be in range and the slot must be empty.
 * @param child Subtree whose ownership moves to tree; must not be NULL.
 */
void treeSetChild(Tree *tree, int index, Tree *child);

/**
 * Compute the height of a tree.
 * @param tree Tree to measure; NULL is allowed.
 * @return 0 for NULL, 1 for a leaf, otherwise 1 plus the tallest child.
 */
int treeHeight(const Tree *tree);

/**
 * Visit a tree pre-order, root first.
 * @param tree Tree to visit; NULL is allowed.
 * @param visit Visitor; must not be NULL when tree is not NULL.
 * @param ctx Opaque context passed to visit.
 * @return 0 when the whole tree was visited, otherwise the non-zero value
 *     returned by visit.
 */
int treePreOrder(const Tree *tree, TreeVisitFn visit, void *ctx);

#endif // UTIL_TREE_H
