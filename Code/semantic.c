#include "semantic.h"


//High-level Definitions
void Program(Node *root) {
  //Program:        ExtDefList
  if (root == NULL) return;
  assert(root->child[0]);
  assert(root->childnum == 1);
  if (!strcmp("ExtDefList", root->child[0]->type)) {
    ExtDefList(root->child[0]->type);
  }
}
