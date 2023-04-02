#include<stdio.h>
#include<assert.h>
#include<stdlib.h>
#include<string.h>


extern int yyrestart();

extern int yylineno;

extern int yyparse();

struct Node {
    char content[32];//终结符的内容
    char type[32];//非终结符和终结符的名字
    int childnum;
    struct Node *child[10];
    int lineno;
};
typedef struct Node Node;
Node *Root;

Node *new_node(char *yytext, char *type);

void node_insert(int num, Node *father, Node *child1, Node *child2, Node *child3, Node *child4);

void node_insert5(Node *father, Node *child1, Node *child2, Node *child3, Node *child4, Node *child5);

void node_insert7(Node *father, Node *child1, Node *child2, Node *child3, Node *child4, Node *child5, Node *child6,
                  Node *child7);

void print_tree(Node *root, int spacenum);
