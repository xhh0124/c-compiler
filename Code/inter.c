#include "inter.h"

Type consttype;
int DecSize;
char relop[4];
int tmpNum, labelNum;
Type optype;

InterCode Codes[MAX_LINE];
int CodeIndex;


void InterCodeInit() {
  CodeIndex = 0;
  for (int i = 0; i < MAX_LINE; i++) Codes[i] = NULL;
  consttype = (Type) malloc(sizeof(struct Type_));
  consttype->kind = BASIC;
  consttype->u.basic = INT_TYPE;
  tmpNum = 1;
  labelNum = 1;
  DecSize = 0;
  memset(relop, 0, 4);
}

FieldList TGetVarOrDec(char *name) {
  if (name == NULL) assert(0);
  unsigned int key = hash_pjw(name);
  FieldList fieldList = HashTable[key];
  while (fieldList != NULL) {
    if (!strcmp(name, fieldList->name)) {
      //assert(只有一个有效作用域)
      if (fieldList->type->kind == STRDEF) {
        return fieldList;
      }
      {
        int flag = 0;
        for (int i = 0; i < SCOPESIZE; i++) {
          if (fieldList->scope[i].valid == 1 && flag == 0) flag = 1;
          else if (fieldList->scope[i].valid == 1 && flag == 1) assert(0);
        }
      }
      for (int i = 0; i < SCOPESIZE; i++) {
        if (fieldList->scope[i].valid == 1) {
          fieldList->type = fieldList->scope[i].type;
          return fieldList;
        }
      }
      assert(0);
    }
    key = (key + DIFF) % HASHSIZE;
    fieldList = HashTable[key];
  }
  assert(0);
}

void AddCode(InterCode IR) {
  Codes[CodeIndex] = IR;
  CodeIndex++;
}

int GetDecSize(Type varType) {
  if (varType->kind == STRDEF) assert(0);
  if (varType->kind == BASIC) {
    assert(varType->u.basic == INT_TYPE);
    return 4;
  }
  if (varType->kind == ARRAY) {
    return varType->u.array.size * GetDecSize(varType->u.array.elem);
  }
  if (varType->kind == STRUCTURE) {
    FieldList fieldList = varType->u.structure;
    int total = 0;
    while (fieldList != NULL) {
      total = total + GetDecSize(fieldList->type);
      fieldList = fieldList->tail;
    }
    return total;
  }
  assert(0);
}

//GetCode:LABELCODE, FUNCCODE,
//GetCode:GOTO, RETURN, DEC, ARG, PARAM, READ, WRITE
//GetBCode:ASSIGN, ADD, SUB, MUL, DIV,
//GetBCode:ADDRTOLEFT, STARTOLEFT, STARFROMLEFT,IFGOTO,CALL
void GetCode(int CodeKind, Operand arg) {
  InterCode code = (InterCode) malloc(sizeof(struct InterCode_));
  code->kind = CodeKind;
  code->arg1 = arg;
  if (CodeKind == DEC) code->u.DecSize = DecSize;
  AddCode(code);
}

void GetBCode(int CodeKind, Operand arg1, Operand arg2, Operand result) {
  InterCode code = (InterCode) malloc(sizeof(struct InterCode_));
  code->kind = CodeKind;
  code->arg1 = arg1;
  code->arg2 = arg2;
  code->result = result;
  if (CodeKind == ASSIGN) result->isAddr = arg1->isAddr;
  else if (CodeKind == ADDRTOLEFT) {
    assert(arg1->isAddr == 0);
    result->isAddr = 1;
  } else if (CodeKind == STARTOLEFT) {
    assert(arg1->isAddr == 1);
    result->isAddr = 0;
  } else if (CodeKind == STARFROMLEFT) assert(result->isAddr == 1);
  else if (CodeKind == ADD || CodeKind == SUB || CodeKind == MUL || CodeKind == DIV) {
    assert(arg1->isAddr == 1 || arg1->type->kind == BASIC);
    assert(arg2->isAddr == 1 || arg2->type->kind == BASIC);
    if (arg1->isAddr == 1) result->type = arg1->type;
    else result->type = arg2->type;
  } else if (CodeKind == IFGOTO) strcpy(code->u.relop, relop);
  if (arg2 == NULL && CodeKind != IFGOTO && CodeKind != CALL) result->type = arg1->type;
  else if (CodeKind == CALL) {
    if (result->kind != CONSTATNT) {
      assert(arg1->kind == FUNC);
      result->type = TGetVarOrDec(arg1->u.name)->type->u.func.funcType;
    }
  }
  AddCode(code);
}

enum {
    NEW_TEMP, NEW_LABEL, NEW_CONST, NEW_FUNC, NEW_VAR,
};

Operand GetOperand(int kind, int Const, char *name) {
  Operand op = (Operand) malloc(sizeof(struct Operand_));
  switch (kind) {
    case NEW_TEMP:
      op->kind = TTMP;
      op->u.var_no = tmpNum++;
      break;
    case NEW_LABEL:
      op->kind = LABEL;
      op->u.label_no = labelNum++;
      break;
    case NEW_CONST:
      op->kind = CONSTATNT;
      op->u.value = Const;
      op->type = consttype;
      break;
    case NEW_FUNC:
      op->kind = FUNC;
      op->u.name = name;
      op->type = optype;
      break;
    case NEW_VAR:
      op->kind = VARIABLE;
      op->u.name = name;
      op->type = optype;
      break;
    default:
      assert(0);
  }
  op->isAddr = 0;
  optype = NULL;
  return op;
}

int assignoptimal = 0;

Operand CheckOptimal(Node *exp) {
  assert(!strcmp(exp->type, "Exp"));
  int flag = 0;
  if (assignoptimal == 1) flag = assignoptimal--;
  if (exp->childnum == 1) {
    Node *node = exp->child[0];
    if (!strcmp(node->type, "INT")) {
      int value = atoi(node->content);
      return GetOperand(NEW_CONST, value, NULL);
    }
    if (!strcmp(node->type, "ID")) {
      char *name = node->content;
      Type type = TGetVarOrDec(name)->type;
      if (type->kind == BASIC) {
        optype = type;
        return GetOperand(NEW_VAR, 0, name);
      }
    }
  }
  if (exp->childnum == 3 && flag == 1) {
    Node *bop = exp->child[1];
    if (!strcmp(bop->type, "PLUS") || !strcmp(bop->type, "MINUS") || !strcmp(bop->type, "STAR") ||
        !strcmp(bop->type, "DIV")) {
      char *t1 = NULL;
      char *t2 = NULL;
      Node *exp1 = exp->child[0];
      for (int i = 0; i < 2; i++) {
        if (exp1->childnum == 1) {
          Node *node = exp1->child[0];
          if (!strcmp(node->type, "INT")) {
            t2 = (char *) malloc(11);
            strcat(t2, "#");
            strcat(t2, node->content);
          }
          if (!strcmp(node->type, "ID")) {
            char *name = node->content;
            Type type = TGetVarOrDec(name)->type;
            if (type->kind == BASIC) t2 = name;
          }
        }
        if (i == 0) {
          t1 = t2;
          t2 = NULL;
          exp1 = exp->child[2];
        }
      }
      if (t1 != NULL && t2 != NULL) {
        char *resname = (char *) malloc(40);
        strcat(resname, t1);
        strcat(resname, " ");
        if (!strcmp(bop->type, "PLUS")) strcat(resname, "+ ");
        else if (!strcmp(bop->type, "MINUS")) strcat(resname, "- ");
        else if (!strcmp(bop->type, "STAR")) strcat(resname, "* ");
        else if (!strcmp(bop->type, "DIV")) strcat(resname, "/ ");
        strcat(resname, t2);
        optype = consttype;
        return GetOperand(NEW_VAR, 0, resname);
      }
      Operand res;
    }
  }
  return GetOperand(NEW_TEMP, 0, NULL);
}

Operand AddressToValue(Operand taddr) {
  if (taddr->isAddr == 1) {
    Operand tvalue = GetOperand(NEW_TEMP, 0, NULL);
    GetBCode(STARTOLEFT, taddr, NULL, tvalue);
    return tvalue;
  }
  return taddr;
}

//Exp:            1Exp ASSIGNOP Exp
//    |           2Exp AND Exp   a&b
//    |           3Exp OR Exp    a|b
//    |           4Exp RELOP Exp a>b
//    |           5Exp PLUS Exp  a+b
//    |           6Exp MINUS Exp a-b
//    |           7Exp STAR Exp  a*b
//    |           8Exp DIV Exp   a/b
//    |           9LP  Exp RP    (a)
//    |           10MINUS Exp     -a
//    |           11NOT Exp       ~a
//    |           12ID LP Args RP a(b)
//    |           13ID LP RP      a()
//    |           14Exp LB Exp RB a[b]
//    |           15Exp DOT ID    a.b
//    |           16ID | INT | FLOAT
void TExp(Node *node, Operand place) {
  if (node->childnum == 1) {//16
    Node *first = node->child[0];
    if (!strcmp(first->type, "ID")) {
      FieldList id = TGetVarOrDec(first->content);
      optype = id->type;
      Operand name = GetOperand(NEW_VAR, 0, id->name);
      if (place != NULL) {
        if (id->type->kind == BASIC)
          GetBCode(ASSIGN, name, NULL, place);
        if (id->type->kind == ARRAY || id->type->kind == STRUCTURE) {
          if (id->isparam != 114) GetBCode(ADDRTOLEFT, name, NULL, place);
          else {//发现是参数，说明本来就是个地址，所以要这样
            name->isAddr = 1;
            GetBCode(ASSIGN, name, NULL, place);
          }
        }
      }
    } else if (!strcmp(first->type, "INT")) {
      Operand Const = GetOperand(NEW_CONST, atoi(first->content), NULL);
      if (place != NULL) GetBCode(ASSIGN, Const, NULL, place);
    } else
      assert(0);
    return;
  }

  if (!strcmp(node->child[1]->type, "ASSIGNOP")) {//1
    Node *exp1 = node->child[0];
    Node *exp2 = node->child[2];
    //一定是值传给值
    //但是有以下四种情况，前两种当左值为变量时出现，后两种当左值为数组结构体时出现
    //NoAddr = NoAddr  ASSIGN:        x  :=  y
    //NoAddr = Addr    STARTOLEFT:    x  := *y
    //Addr   = NoAddr  STARTFROMLEFT: *x :=  y
    //Addr   = Addr    STARTOLEFT:    t  := *y
    //                 STARFROMLEFT:  *x :=  t
    if (exp1->childnum == 1) {
      FieldList id = TGetVarOrDec(exp1->child[0]->content);
      assignoptimal = 1;
      Operand t = CheckOptimal(exp2);
      Operand name = GetOperand(NEW_VAR, 0, id->name);
      if (t->kind == TTMP) TExp(exp2, t);//先生成一个来记住这个右值
      if (t->isAddr == 1)
        GetBCode(STARTOLEFT, t, NULL, name);
      else GetBCode(ASSIGN, t, NULL, name);//再来交给左值
      if (place != NULL) GetBCode(ASSIGN, name, NULL, place);
      return;
    }
    //结构体或者数组的时候，生成如下代码
    // tleft = addr(左值)
    // tright = addr(右值) or 右值
    // *tleft = (*)tright
    Operand tleft = GetOperand(NEW_TEMP, 0, NULL);
    TExp(exp1, tleft);
    assert(tleft->isAddr == 1);
    Operand tright = CheckOptimal(exp2);
    if (tright->kind == TTMP) TExp(exp2, tright);
    if (tright->isAddr == 0) {
      GetBCode(STARFROMLEFT, tright, NULL, tleft);
      if (place != NULL) GetBCode(STARTOLEFT, tleft, NULL, place);
    } else {
      Operand ttmp = GetOperand(NEW_TEMP, 0, NULL);
      GetBCode(STARTOLEFT, tright, NULL, ttmp);
      GetBCode(STARFROMLEFT, ttmp, NULL, tleft);
      if (place != NULL) GetBCode(STARTOLEFT, tleft, NULL, place);
    }
    return;
  }

  Node *bop = node->child[1];
  Node *op = node->child[0];
  if (!strcmp(bop->type, "AND") || !strcmp(bop->type, "OR") || !strcmp(bop->type, "RELOP") ||
      !strcmp(op->type, "NOT")) {//2-4,11
    Operand label1 = GetOperand(NEW_LABEL, 0, NULL);
    Operand label2 = GetOperand(NEW_LABEL, 0, NULL);
    Operand Const0 = GetOperand(NEW_CONST, 0, NULL);
    Operand Const1 = GetOperand(NEW_CONST, 1, NULL);
    if (place != NULL) GetBCode(ASSIGN, Const0, NULL, place);
    TCondition(node, label1, label2);
    GetCode(LABELCODE, label1);
    if (place != NULL) GetBCode(ASSIGN, Const1, NULL, place);
    GetCode(LABELCODE, label2);
    return;
  }

  if (!strcmp(bop->type, "PLUS") || !strcmp(bop->type, "MINUS") || !strcmp(bop->type, "STAR") ||
      !strcmp(bop->type, "DIV")) {//5-8
    Node *exp1 = node->child[0];
    Node *exp2 = node->child[2];
    Operand t1 = CheckOptimal(exp1);
    Operand t2 = CheckOptimal(exp2);
    if (t1->kind == TTMP) TExp(exp1, t1);
    if (t2->kind == TTMP) TExp(exp2, t2);
    t1 = AddressToValue(t1);
    t2 = AddressToValue(t2);
    if (!strcmp(bop->type, "PLUS") && (place != NULL)) GetBCode(ADD, t1, t2, place);
    else if (!strcmp(bop->type, "MINUS") && (place != NULL)) GetBCode(SUB, t1, t2, place);
    else if (!strcmp(bop->type, "STAR") && (place != NULL)) GetBCode(MUL, t1, t2, place);
    else if (!strcmp(bop->type, "DIV") && (place != NULL)) GetBCode(DIV, t1, t2, place);
    return;
  }

  if (!strcmp(op->type, "LP") || !strcmp(op->type, "MINUS")) {//9-10 取负和括号
    Operand t = CheckOptimal(node->child[1]);
    Operand Const0 = GetOperand(NEW_CONST, 0, NULL);
    if (t->kind == TTMP) {
      TExp(node->child[1], t);
      t = AddressToValue(t);
    }
    if (!strcmp(op->type, "MINUS") && (place != NULL)) GetBCode(SUB, Const0, t, place);
    else if (!strcmp(op->type, "LP") && (place != NULL)) GetBCode(ASSIGN, t, NULL, place);
    return;
  }

  if (!strcmp(node->child[0]->type, "ID") && node->childnum == 3) {//12 函数调用
    FieldList func = TGetVarOrDec(node->child[0]->content);
    optype = func->type;
    Operand funcname = GetOperand(NEW_FUNC, 0, func->name);
    if (place == NULL) place = GetOperand(NEW_TEMP, 0, NULL);

    if (!strcmp(func->name, "read")) {
      GetCode(READ, place);
      place->type = consttype;
    } else GetBCode(CALL, funcname, NULL, place);

    return;
  }

  if (!strcmp(node->child[0]->type, "ID") && node->childnum == 4) {//13 带参数函数调用
    FieldList func = TGetVarOrDec(node->child[0]->content);
    optype = func->type;
    Operand funcname = GetOperand(NEW_FUNC, 0, func->name);
    Operand argList[30];
    for (int i = 0; i < 30; i++) argList[i] = NULL;
    TArgs(node->child[2], argList, 1);
    if (!strcmp(func->name, "write")) {
      argList[1] = AddressToValue(argList[1]);
      GetCode(WRITE, argList[1]);
      if (place != NULL) GetBCode(ASSIGN, GetOperand(NEW_CONST, 0, NULL), NULL, place);
      return;
    }
    int index = 29;
    while (index >= 0) {
      if (argList[index] != NULL)
        GetCode(ARG, argList[index]);
      index--;
    }
    if (place == NULL) place = GetOperand(NEW_TEMP, 0, NULL);
    GetBCode(CALL, funcname, NULL, place);
    return;
  }

  if (!strcmp(node->child[1]->type, "LB")) {//14 数组访问
    //node 是一个数组(XXX[index]) 我们需要做的是获取地址然后传给place
    Operand tarray = GetOperand(NEW_TEMP, 0, NULL);
    TExp(node->child[0], tarray);//tarray获得的是id的值 或者复杂结构体的地址
    assert(tarray->type->kind == ARRAY);
    int size = GetDecSize(tarray->type->u.array.elem);
    assert(tarray->isAddr == 1);
    Operand tindex = CheckOptimal(node->child[2]);
    if (tindex->kind == TTMP) {
      TExp(node->child[2], tindex);
      tindex = AddressToValue(tindex);
    }
    assert(tindex->type->kind == BASIC);
    //保证tarray还是一个地址
    Operand bias = GetOperand(NEW_TEMP, 0, NULL);
    Operand opsize = GetOperand(NEW_CONST, size, NULL);
    GetBCode(MUL, tindex, opsize, bias);
    if (place != NULL) {
      GetBCode(ADD, tarray, bias, place);
      place->type = tarray->type->u.array.elem;
      place->isAddr = 1;//No need
    }
    return;
  }

  if (!strcmp(node->child[1]->type, "DOT")) {//15 结构体访问
    Operand ts = GetOperand(NEW_TEMP, 0, NULL);
    TExp(node->child[0], ts);
    assert(ts->isAddr == 1);
    assert(ts->type->kind == STRUCTURE);
    FieldList field = ts->type->u.structure;//第一个域
    int bias = 0;
    while (strcmp(field->name, node->child[2]->content) != 0) {
      bias = bias + GetDecSize(field->type);
      field = field->tail;
    }
    Operand tbias = GetOperand(NEW_CONST, bias, NULL);
    if (place != NULL) {
      GetBCode(ADD, ts, tbias, place);
      place->type = field->type;
      place->isAddr = 1;//No need
    }
    return;
  }
  assert(0);
}

void TProgram(Node *root) {
  if (root == NULL) return;
  if (!strcmp(root->child[0]->type, "ExtDefList")) {
    TExtDefList(root->child[0]);
  }
}

void TExtDefList(Node *node) {
  if (node == NULL) return;
  if (node->childnum == 2) {
    TExtDef(node->child[0]);
    TExtDefList(node->child[1]);
  }
}

//ExtDef:     Specifier ExtDecList SEMI 全局变量的定义，不支持
//|           Specifier SEMI            结构体的定义
//|           Specifier FunDec CompSt   函数的定义
//|           Specifier FunDec SEMI     函数的声明，不支持
void TExtDef(Node *node) {
  assert(strcmp(node->child[1]->type, "ExtDecList") != 0);
  if (!strcmp(node->child[1]->type, "FunDec")) {
    assert(strcmp(node->child[2]->type, "SEMI"));
    TFunDec(node->child[1]);
    TCompSt(node->child[2]);
  }
}

//VarDec:         ID                单个变量的定义
//|               VarDec LB INT RB  数组变量的定义
FieldList TVarDec(Node *node) {
  //都被注册过了，返回一手注册的那个变量
  while (strcmp(node->child[0]->type, "ID") != 0)
    node = node->child[0];
  assert(node->child[0]->content != NULL);
  FieldList fieldList = TGetVarOrDec(node->child[0]->content);
  return fieldList;
}


//FunDec:     ID LP VarList RP  函数签名的定义
//|           ID LP RP          没有参数

//VarList:    ParamDec COMMA VarList  函数实参
//|           ParamDec                一个实参
//ParamDec:   Specifier VarDec        一个实参
void TFunDec(Node *node) {
  char *funcname = node->child[0]->content;
  FieldList func = TGetVarOrDec(funcname);
  assert(func->type->u.func.funcType->kind == BASIC);
  //函数定义:     FUNCTION f :
  optype = func->type;
  Operand funcop = GetOperand(NEW_FUNC, 0, funcname);
  CodeIndex++;
  GetCode(FUNCCODE, funcop);
  //函数取参:     PARAM x
  FieldList param = func->type->u.func.params;
  int paramNum = func->type->u.func.paramNum;
  for (int i = 0; i < paramNum; i++) {
    //可能的内容:BASIC,STRUCTURE,ONE-ARRAY
    assert(param->type->kind == BASIC || param->type->kind == ARRAY || param->type->kind == STRUCTURE);
    optype = param->type;
    Operand paramop = GetOperand(NEW_VAR, 0, param->name);
    if (param->type->kind != BASIC) param->isparam = 114;
    GetCode(PARAM, paramop);
    param = param->tail;
  }
}

//CompSt:         LC DefList StmtList RC  函数的内容先是定义，后是赋值
//DefList:        Def DefList           局部变量的定义
//|               empty
//Def:            Specifier DecList SEMI 与全局类似
//StmtList:       Stmt StmtList           语句集合
//|               empty
void TCompSt(Node *node) {
  Node *def = node->child[1];
  Node *stmt = node->child[2];
  while (def != NULL) {
    TDecList(def->child[0]->child[1]);
    def = def->child[1];
  }
  while (stmt != NULL) {
    TStmt(stmt->child[0]);
    stmt = stmt->child[1];
  }
}

//Stmt:           Exp SEMI
//    |           RETURN Exp SEMI
//    |           CompSt
//    |           IF LP Exp RP Stmt
//    |           IF LP Exp RP Stmt ELSE Stmt
//    |           WHILE LP Exp RP Stmt
void TStmt(Node *node) {
  Node *first = node->child[0];
  if (!strcmp(first->type, "Exp")) {
    TExp(first, NULL);
    return;
  } else if (!strcmp(first->type, "RETURN")) {
    Operand t = CheckOptimal(node->child[1]);
    if (t->kind == TTMP) {
      TExp(node->child[1], t);
      t = AddressToValue(t);
    }
    GetCode(RETURN, t);
    return;
  } else if (!strcmp(first->type, "CompSt")) {
    TCompSt(first);
    return;
  } else if (!strcmp(first->type, "IF")) {
    int haveElse = 0;
    if (node->childnum == 7) haveElse = 1;
    Operand label1 = GetOperand(NEW_LABEL, 0, NULL);
    Operand label2 = GetOperand(NEW_LABEL, 0, NULL);
    Operand label3 = NULL;
    if (haveElse) { label3 = GetOperand(NEW_LABEL, 0, NULL); }
    TCondition(node->child[2], label1, label2);
    GetCode(LABELCODE, label1);
    TStmt(node->child[4]);
    if (haveElse) GetCode(GOTO, label3);
    GetCode(LABELCODE, label2);
    if (haveElse) {
      TStmt(node->child[6]);
      GetCode(LABELCODE, label3);
    }
    return;
  } else if (!strcmp(first->type, "WHILE")) {
    Operand label1 = GetOperand(NEW_LABEL, 0, NULL);
    Operand label2 = GetOperand(NEW_LABEL, 0, NULL);
    Operand label3 = GetOperand(NEW_LABEL, 0, NULL);
    GetCode(LABELCODE, label1);
    TCondition(node->child[2], label2, label3);
    GetCode(LABELCODE, label2);
    TStmt(node->child[4]);
    GetCode(GOTO, label1);
    GetCode(LABELCODE, label3);
    return;
  }
  assert(0);
}

//DecList:        Dec                   与全局类似
//|               Dec COMMA DecList
void TDecList(Node *node) {
  while (node->childnum != 1) {
    TDec(node->child[0]);
    node = node->child[2];
  }
  TDec(node->child[0]);
}

//Dec:            VarDec                还是变量定义
//|               VarDec ASSIGNOP Exp   赋值
void TDec(Node *node) {
  //对应当结构体和数组定义的时候，我们需要开辟空间
  //DEC x [size]
  FieldList fieldList = TVarDec(node->child[0]);
  Type VarType = fieldList->type;
  assert(VarType != NULL);

  if (VarType->kind == ARRAY || VarType->kind == STRUCTURE) {
    optype = VarType;
    Operand op = GetOperand(NEW_VAR, 0, fieldList->name);
    DecSize = GetDecSize(VarType);
    GetCode(DEC, op);
  }
  if (node->childnum == 3) {
    Node *exp = node->child[2];
    optype = VarType;//似乎不用
    Operand op = GetOperand(NEW_VAR, 0, fieldList->name);
    assignoptimal = 1;
    Operand ttmp = CheckOptimal(exp);
    if (ttmp->kind == TTMP) {
      TExp(exp, ttmp);//先生成一个来记住这个右值
      ttmp = AddressToValue(ttmp);
    }
    GetBCode(ASSIGN, ttmp, NULL, op);
    return;
  }
}

//接受的node节点是一个Exp
//可能有如下结构:
//    |           Exp RELOP Exp a>b
//    |           NOT Exp     ~a
//    |           Exp AND Exp   a&b
//    |           Exp OR Exp    a|b
//    |           while/if引发的不清楚的表达式(除了上述四个)
void TCondition(Node *node, Operand True, Operand False) {
  if (node->childnum == 3) {
    if (!strcmp(node->child[1]->type, "RELOP")) {
      Operand t1 = CheckOptimal(node->child[0]);
      if (t1->kind == TTMP) {
        TExp(node->child[0], t1);
        t1 = AddressToValue(t1);
      }
      Operand t2 = CheckOptimal(node->child[2]);
      if (t2->kind == TTMP) {
        TExp(node->child[2], t2);
        t2 = AddressToValue(t2);
      }
      char *op = node->child[1]->content;
      strcpy(relop, op);
      GetBCode(IFGOTO, t1, t2, True);
      GetCode(GOTO, False);
      return;
    }
    if (!strcmp(node->child[1]->type, "AND")) {
      Operand label = GetOperand(NEW_LABEL, 0, NULL);
      TCondition(node->child[0], label, False);
      GetCode(LABELCODE, label);
      TCondition(node->child[2], True, False);
      return;
    }
    if (!strcmp(node->child[1]->type, "OR")) {
      Operand label = GetOperand(NEW_LABEL, 0, NULL);
      TCondition(node->child[0], True, label);
      GetCode(LABELCODE, label);
      TCondition(node->child[2], True, False);
      return;
    }
  }
  if (node->childnum == 2 && !strcmp(node->child[0]->type, "NOT")) {
    TCondition(node->child[1], False, True);
    return;
  }

  Operand t = CheckOptimal(node);
  if (t->kind == TTMP) {
    TExp(node, t);
    t = AddressToValue(t);
  }
  strcpy(relop, "!=");
  GetBCode(IFGOTO, t, GetOperand(NEW_CONST, 0, NULL), True);
  GetCode(GOTO, False);
  return;
}

//Args:           Exp COMMA Args        ???·····
//    |           Exp
void TArgs(Node *node, Operand arglist[], int index) {
  arglist[index] = CheckOptimal(node->child[0]);
  if (arglist[index]->kind == TTMP) TExp(node->child[0], arglist[index]);
  if (arglist[index]->type->kind == BASIC) arglist[index] = AddressToValue(arglist[index]);
  if (node->childnum == 3) TArgs(node->child[2], arglist, index + 1);
}

char *opstr(Operand op) {
  if (op == NULL) return "NULL";
  char *tmp = (char *) malloc(20 * sizeof(char));
  switch (op->kind) {
    case VARIABLE:
      return op->u.name;
    case CONSTATNT:
      sprintf(tmp, "#%d", op->u.value);
      return tmp;
    case FUNC:
      return op->u.name;
    case LABEL:
      sprintf(tmp, "label%d", op->u.label_no);
      return tmp;
    case TTMP:
      sprintf(tmp, "t%d", op->u.label_no);
      return tmp;
    default:
      assert(0);
  }
}

void PrintCode(char *file) {
  FILE *fp = stdout;
  if (file != NULL) {
    fp = fopen(file, "w");
  }
  if (fp == NULL) assert(0);
  for (int i = 1; i < CodeIndex; i++) {
    InterCode code = Codes[i];
    if (code == NULL) {
      fprintf(fp, "\n");
      continue;
    }
    Operand arg1 = code->arg1;
    Operand arg2 = code->arg2;
    Operand result = code->result;
    switch (code->kind) {
      case LABELCODE:
        fprintf(fp, "LABEL %s : ", opstr(arg1));
        break;
      case FUNCCODE:
        fprintf(fp, "FUNCTION %s : ", opstr(arg1));
        break;
      case ASSIGN:
        fprintf(fp, "%s := %s", opstr(result), opstr(arg1));
        break;
      case ADD:
        fprintf(fp, "%s := %s + %s", opstr(result), opstr(arg1), opstr(arg2));
        break;
      case SUB:
        fprintf(fp, "%s := %s - %s", opstr(result), opstr(arg1), opstr(arg2));
        break;
      case MUL:
        fprintf(fp, "%s := %s * %s", opstr(result), opstr(arg1), opstr(arg2));
        break;
      case DIV:
        fprintf(fp, "%s := %s / %s", opstr(result), opstr(arg1), opstr(arg2));
        break;
      case GOTO:
        fprintf(fp, "GOTO %s", opstr(arg1));
        break;
      case IFGOTO:
        fprintf(fp, "IF %s %s %s GOTO %s", opstr(arg1), code->u.relop, opstr(arg2), opstr(result));
        break;
      case RETURN:
        fprintf(fp, "RETURN %s", opstr(arg1));
        break;
      case DEC:
        fprintf(fp, "DEC %s %d", opstr(arg1), code->u.DecSize);
        break;
      case ARG:
        fprintf(fp, "ARG %s", opstr(arg1));
        break;
      case CALL:
        fprintf(fp, "%s := CALL %s", opstr(result), opstr(arg1));
        break;
      case PARAM:
        fprintf(fp, "PARAM %s", opstr(arg1));
        break;
      case READ:
        fprintf(fp, "READ %s", opstr(arg1));
        break;
      case WRITE:
        fprintf(fp, "WRITE %s", opstr(arg1));
        break;
      case ADDRTOLEFT:
        fprintf(fp, "%s := &%s", opstr(result), opstr(arg1));
        break;
      case STARTOLEFT:
        fprintf(fp, "%s := *%s", opstr(result), opstr(arg1));
        break;
      case STARFROMLEFT:
        fprintf(fp, "*%s := %s", opstr(result), opstr(arg1));
        break;
      default:
        assert(0);
    }
    fprintf(fp, "\n");
  }
}