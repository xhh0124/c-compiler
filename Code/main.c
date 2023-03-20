#include<stdio.h>
#include<assert.h>
#include<stdlib.h>
#include<string.h>

extern int yyrestart();

extern int yylineno;

extern int yyparse();

int error = 0;
struct Node {
    char content[256];
    char type[32];
    int childnum;
    struct Node *child[10];
    int lineno;
};
typedef struct Node Node;
Node *root;

Node *new_node(char *yytext, char *type) {
  //printf("new:%s,%s\n", yytext,type);
  Node *node = (Node *) malloc(sizeof(Node));
  memset(node->type, '\0', 32);
  strcpy(node->type, type);

  if (yytext != NULL) {
    memset(node->content, '\0', 32);
    strcpy(node->content, yytext);
  }
  node->childnum = 0;
  for (int i = 0; i < 10; i++) {
    node->child[i] = NULL;
  }
  if (yytext != NULL)
    node->lineno = yylineno;

  //printf("finishnew:%s\n", type);
  return node;
}

void node_insert(int num, Node *father, Node *child1, Node *child2, Node *child3, Node *child4) {
  father->childnum = num;
  //printf("insert finish\n");
  Node *child[4] = {child1, child2, child3, child4};
  //for (int i = 0; i < num; i++) assert(child[i] != NULL);
  for (int i = 0; i < num; i++) {
    father->child[i] = child[i];
  }
  if (child1 != NULL)
    father->lineno = child1->lineno;
  //printf("insert finish\n");
  return;
}

void node_insert5(Node *father, Node *child1, Node *child2, Node *child3, Node *child4, Node *child5) {
  father->child[0] = child1;
  father->child[1] = child2;
  father->child[2] = child3;
  father->child[3] = child4;
  father->child[4] = child5;
  father->lineno = child1->lineno;
  father->childnum = 5;
  return;
}

void node_insert7(Node *father, Node *child1, Node *child2, Node *child3, Node *child4, Node *child5, Node *child6,
                  Node *child7) {
  node_insert5(father, child1, child2, child3, child4, child5);
  father->child[5] = child6;
  father->child[6] = child7;
  father->childnum = 7;
  return;
}

void print_tree(Node *root, int spacenum) {
  if (root == NULL) return;
  for (int i = 1; i <= spacenum; i++) printf("  ");
  if (strcmp(root->type, "INT8") != 0 && strcmp(root->type, "INT16") != 0)
    printf("%s", root->type);
  //printf("%s",root->content);
  if (root->childnum != 0) printf(" (%d)", root->lineno);
  else if (strcmp(root->type, "ID") == 0) printf(": %s", root->content);
  else if (strcmp(root->type, "TYPE") == 0) printf(": %s", root->content);
  else if (strcmp(root->type, "INT") == 0) printf(": %u", (unsigned) atoi(root->content));
  else if (strcmp(root->type, "INT8") == 0) {
    char *tmp0 = root->content;
    tmp0++;
    char *tmp1 = NULL;
    unsigned res = strtol(tmp0, &tmp1, 8);
    printf("INT: %u", res);
  } else if (strcmp(root->type, "INT16") == 0) {
    char *tmp0 = root->content;
    tmp0++;
    tmp0++;
    char *tmp1 = NULL;
    unsigned int res = strtol(tmp0, &tmp1, 16);
    printf("INT: %u", res);
  } else if (strcmp(root->type, "FLOAT") == 0) {
    float value;
    sscanf (root->content,"%f",&value);
    printf(": %f", value);
  }
  printf("\n");
  for (int i = 0; i < root->childnum; i++)
    print_tree(root->child[i], spacenum + 1);
  return;
}

int main(int argc, char **argv) {
  if (argc <= 1) {
    yyparse();
    return 1;
  }
  FILE *f = fopen(argv[1], "r");
  if (!f) {
    perror(argv[1]);
    return 1;
  }
  yyrestart(f);
  //for(int i=1;i<=30;i++)
  //yylex();
  yyparse();
  if (!error)
    print_tree(root, 0);
  return 0;
}