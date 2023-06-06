#include<stdio.h>
#include<assert.h>
#include<stdlib.h>
#include<string.h>

#define MAX_LINE 12138
typedef struct Operand_ *Operand;
typedef struct BB_ *BB;
struct Operand_ {
    enum {
        VARIABLE, CONSTATNT, LABEL, TTMP
    } kind;
    int value; //对应变量的index以及CONSTANT
};

typedef struct InterCode_ *InterCode;
struct InterCode_ {
    enum {
        LABELCODE, FUNCCODE,
        ASSIGN, ADD, SUB, MUL, DIV,
        ADDRTOLEFT, STARTOLEFT, STARFROMLEFT,
        GOTO, IFGOTO, RETURN, DEC, READ, WRITE
    } kind;
    //3MAC码，直接开三个Operand就得了
    Operand arg1, arg2, result;
    int dead;
    char relop[4];//专门为ifgoto服务
    char *dec;
};

typedef struct BB_ {
    //一个BB包含的intercode首尾
    int code_s, code_e, code_cnt;
    //一个BB的id,与index对应
    int id;
    //CFG图的构建,有前驱和后继
    int prednum;
    int *pred;
    int succ[2];
    //CPFact,0-tmax-1 for t,tmax-varnum for v
    int *constin;
    int *constout;
    //LiveVariable
    int *livein;
    int *liveout;
    //available expr
    int *exprin;
    int *exprout;
    //int * value;
} BB_;
InterCode Codes[MAX_LINE];
BB bbs[MAX_LINE];
int tmax, vmax;
int Dead;
int varNum;
int Codeindex;
int bbindex;

void SetCode(char *buffer);

void InsertCode(char *buffer, int kind);

int getKind(char *buffer);

void getParam(char *string, Operand *op);

void Init(char **argv);

void InitBB();

void ConstructCFG();

void ConstantPropogation();

void LiveVariable();

void DeadCode();

void AvailableExpr();

void meetInto(int *fact, int *target);

int transferNode(BB node, int *in, int *out);

int copy(int *in, int *out);

void PrintCode(char *file);

void Reset();