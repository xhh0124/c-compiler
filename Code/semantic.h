#include<stdbool.h>
#include"tree.h"
//#define debug
#ifdef debug
#define DEBUG(x) printf("%s\n",#x)
#else
#define DEBUG(x)
#endif

typedef struct Type_ *Type;
typedef struct FieldList_ *FieldList;
typedef struct scope_ *scope;
typedef struct Variable Variable;
#define INT_TYPE 1
#define FLOAT_TYPE 2
struct Type_ {
    enum {
        BASIC, ARRAY, STRUCTURE, FUNCTION, ERROR, STRDEF,
    } kind;
    union {
        // 基本类型
        int basic;
        // 数组类型信息包括元素类型与数组大小构成
        struct {
            Type elem;
            int size;
        } array;
        // 函数类型信息包括函数名，参数和返回类型
        struct {
            FieldList params;//参数
            Type funcType;//返回值类型
            int paramNum;//参数数量
            int defined;//是否定义
            int lineno;
        } func;
        // 结构体类型信息是一个链表
        FieldList structure;
    } u;
};

struct Variable {
    scope current;//对应的域
    Type type;//对应的变量类型
    int valid;//是否在这个域被定义过or活跃
};

#define SCOPESIZE 100
struct FieldList_ {
    char *name; // 域的名字
    Type type; // 域的类型
    FieldList tail; // 下一个域
    Variable scope[SCOPESIZE];
    int isparam;
};
//用FieldList来储存一个变量的信息，HashTable构成一个符号表
//name便是解析到ID存到的，结构体还需要储存下一个域tail，其他的不用
//至于type类型怎么来?在分析到Specifier的时候获得，通过malloc
//type在接收到Specifier的时候得到，FieldList在接收到ID的时候得到

struct scope_ {
    int id;//现在域id
    int pid;//父域id
    scope parent;
};

#define HASHSIZE 0x3fff
#define DIFF 3

FieldList HashTable[HASHSIZE];
scope GlobalScope;
int Scopeid;
scope CurrentScope;

unsigned int hash_pjw(char *name);

//Handler function
void PrintSymbolTable();

void SyntaxInit();

int HashTableInsert(FieldList fieldList);

int TypeEqual(Type type1, Type type2);

FieldList getVarOrDec(char *name);

void NewScope();

void DeleteScope();

//High-level Definitions
void Program(Node *root);

void ExtDefList(Node *node);

void ExtDef(Node *node);

void ExtDecList(Node *node, Type type);

//Specifiers
Type Specifier(Node *node);

Type StructSpecifier(Node *node);

void OptTag(Node *node, Type type);

//void Tag(Node *node,Type type);//trivial

//Declarators
FieldList VarDec(Node *node, Type type);

void FunDec(Node *node, Type type, int defined);

//Type VarList(Node *node);

//void ParamDec(Node *node);

//Statements
void CompSt(Node *node, Type type);

void StmtList(Node *node, Type type);

void Stmt(Node *node, Type type);

//Local Definitions
void DefList(Node *node);

void Def(Node *node);

void DecList(Node *node, Type type);

FieldList Dec(Node *node, Type type, int isStruct);

//Expressions
Type Exp(Node *node);

//void Args(Node *node);


