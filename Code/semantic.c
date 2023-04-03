#include "semantic.h"

FieldList HashTable[0x3fff];

void init() {
  for (int i = 0; i < 0x3fff; i++) {
    HashTable[i] = NULL;
  }
  return;
}

unsigned int hash_pjw(char *name) {
  unsigned int val = 0, i;
  for (; *name; ++name) {
    val = (val << 2) + *name;
    if (i = val & ~0x3fff) val = (val ^ (i >> 12)) & 0x3fff;
  }
  return val;
}

//High-level Definitions
//Program:        ExtDefList
void Program(Node *root) {
  if (root == NULL) return;
  assert(root->child[0]);
  assert(root->childnum == 1);
  if (!strcmp(root->child[0]->type, "ExtDefList")) {
    ExtDefList(root->child[0]);
  }
}

//ExtDefList:     ExtDef ExtDefList |   \empty
void ExtDefList(Node *node) {
  if (node == NULL) return;
  assert(node->childnum == 2 || node->childnum == 0);
  if (node->childnum == 2) {
    ExtDef(node->child[0]);
    ExtDefList(node->child[1]);
  }
}

//ExtDef:     Specifier ExtDecList SEMI
//|           Specifier SEMI
//|           Specifier FunDec CompSt
//|           Specifier FunDec SEMI
void ExtDef(Node *node) {
  Type specifier = Specifier(node->child[0]);
  if (!strcmp(node->child[1]->type, "ExtDecList")) {
    ExtDecList(node->child[1], specifier);
  }
  if (!strcmp(node->child[1]->type, "FunDec")) {
    //TODO Func
  }
}

//ExtDecList:     VarDec
//|               VarDec COMMA ExtDecList
void ExtDecList(Node *node, Type type) {
  VarDec(node->child[0]);
}

//Specifier:      TYPE
//|               StructSpecifier
Type Specifier(Node *node) {
  if (!strcmp(node->child[0]->type, "TYPE")) {
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = BASIC;
    if (strcmp(node->child[0]->content, "FLOAT"))
      type->u.basic = FLOAT_TYPE;
    else type->u.basic = INT_TYPE;
    return type;
  }
  if (!strcmp(node->child[0]->type, "StructSpecifier")) {
    //TODO STRUCT
  }
  assert(0);
}