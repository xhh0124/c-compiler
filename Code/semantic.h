#include"tree.h"

typedef struct Type_ *Type;
typedef struct FieldList_ *FieldList;

#define INT_TYPE 1
#define FLOAT_TYPE 2
struct Type_ {
    enum {
        BASIC, ARRAY, STRUCTURE, FUNCTION
    } kind;
    union {
        // 基本类型
        int basic;
        // 数组类型信息包括元素类型与数组大小构成
        struct {
            Type elem;
            int size;
        } array;

        // 结构体类型信息是一个链表
        FieldList structure;
    } u;
};

struct FieldList_ {
    char *name; // 域的名字
    Type type; // 域的类型
    FieldList tail; // 下一个域
};

unsigned int hash_pjw(char *name);

//Handler function
void init();

//High-level Definitions
void Program(Node *root);

void ExtDefList(Node *node);

void ExtDef(Node *node);

void ExtDecList(Node *node,Type type);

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


