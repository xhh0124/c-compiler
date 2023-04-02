#include"tree.h"

struct Type {
    int type;
};
typedef struct Type Type;

//High-level Definitions
void Program(Node *root);

void ExtDefList(Node *node);

void ExtDef(Node *node);

void ExtDecList(Node *node);

//Specifiers
Type Specifier(Node *node);

Type StructSpecifier(Node *node);

void OptTag(Node *node);

void Tag(Node *node);

//Declarators
void VarDec(Node *node);

void FunDec(Node *node);

Type VarList(Node *node);

void ParamDec(Node *node);

//Statements
void CompSt(Node *node);

void StmtList(Node *node);

void Stmt(Node *node);

//Local Definitions
void DefList(Node *node);

void Def(Node *node);

void DecList(Node *node);

void Dec(Node *node);

//Expressions
Type Exp(Node *node);

void Args(Node *node);


