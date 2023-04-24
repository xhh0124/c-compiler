#include "semantic.h"

#define MAX_LINE 12138
typedef struct Operand_ *Operand;
struct Operand_ {
    enum {
        VARIABLE, CONSTATNT, FUNC, LABEL, TTMP
    } kind;
    union {
        int var_no; //变量t的index TTMP
        int label_no;//label的index LABEL
        int value; //对应的值(常数) CONSTANT
        char *name;//对应的值(函数名,变量名...) VAR,FUNC
    } u;
    int isAddr;
    Type type;
};

typedef struct InterCode_ *InterCode;
struct InterCode_ {
    enum {
        LABELCODE, FUNCCODE,
        ASSIGN, ADD, SUB, MUL, DIV,
        ADDRTOLEFT, STARTOLEFT, STARFROMLEFT,
        GOTO, IFGOTO, RETURN, DEC, ARG, CALL, PARAM, READ, WRITE
    } kind;
    //3MAC码，直接开三个Operand就得了
    Operand arg1, arg2, result;
    union {
        int DecSize;//专门为Dec语句服务
        char relop[4];//专门为ifgoto服务
    } u;
};

InterCode Codes[MAX_LINE];
int CodeIndex;

//handler function
void InterCodeInit();

FieldList TGetVarOrDec(char *name);

void AddCode(InterCode IR);

int GetDecSize(Type varType);

void PrintCode(char* file);

//High-level Definitions
void TProgram(Node *root);

void TExtDefList(Node *node);

void TExtDef(Node *node);

//void TExtDecList(Node *node, Type type);

//Specifiers
Type TSpecifier(Node *node);

Type TStructSpecifier(Node *node);

//void TOptTag(Node *node, Type type);

//void Tag(Node *node,Type type);//trivial

//Declarators
FieldList TVarDec(Node *node, Type type);

void TFunDec(Node *node);

//Type VarList(Node *node);

//void ParamDec(Node *node);

//Statements
void TCompSt(Node *node);

//void TStmtList(Node *node, Type type);

void TStmt(Node *node);

//Local Definitions
//void TDefList(Node *node);

void TDef(Node *node);

void TDecList(Node *node, Type type);

void TDec(Node *node, Type type);

//Expressions
void TExp(Node *node, Operand place);

void TArgs(Node *node, Operand arglist[], int index);

void TCondition(Node *node, Operand True, Operand False);
