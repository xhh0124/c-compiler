#include "inter.h"

typedef struct Varmap_ *Varmap;
struct Varmap_ {
    char *funcname;//所在的函数
    char *name;
    int offset;
    Varmap next;
};//维护一个变量名->对应所在的gp+offset内存的映射

void PrintAsm(char *file);

void PrintFUNC(int funcindex, Varmap map);

void PrintStmt(int index, Varmap map);