#include "semantic.h"

int func_varlist = 0;

void PrintSymbolTable() {
  int d = 0;
  for (int i = 0; i < HASHSIZE; i++) {
    if (HashTable[i] != NULL) {
      FieldList fieldList = HashTable[i];
      printf("No.%d: name:%s\t type:%d(No.%d)\n", d++, fieldList->name, fieldList->type->kind, i);
    }
  }
}

void SyntaxInit() {
  for (int i = 0; i < HASHSIZE; i++) {
    HashTable[i] = NULL;
  }

  Type inttype = (Type) malloc(sizeof(struct Type_));
  *inttype = (struct Type_) {
          .kind=BASIC,
          .u.basic=INT_TYPE
  };
  FieldList read = (FieldList) malloc(sizeof(struct FieldList_));
  read->name = "read";
  Type readtype = (Type) malloc(sizeof(struct Type_));
  *readtype = (struct Type_) {
          .kind=FUNCTION,
          .u.func.params=NULL,
          .u.func.paramNum=0,
          .u.func.defined=1,
          .u.func.funcType=inttype,
          .u.func.lineno=-1
  };
  read->type = readtype;

  FieldList write = (FieldList) malloc(sizeof(struct FieldList_));
  write->name = "write";
  Type writetype = (Type) malloc(sizeof(struct Type_));
  FieldList writeparam = (FieldList) malloc(sizeof(struct FieldList_));
  writeparam->name = "writeparammm";
  writeparam->type = inttype;

  *writetype = (struct Type_) {
          .kind=FUNCTION,
          .u.func.params=writeparam,
          .u.func.paramNum=1,
          .u.func.defined=1,
          .u.func.funcType=inttype,
          .u.func.lineno=-1
  };
  write->type = writetype;

  assert(HashTableInsert(writeparam) && HashTableInsert(read) && HashTableInsert(write));
}


Type errorType() {
  Type type = (Type) malloc(sizeof(struct Type_));
  type->kind = ERROR;
  return type;
};

unsigned int hash_pjw(char *name) {
  unsigned int val = 0, i;
  for (; *name; ++name) {
    val = (val << 2) + *name;
    if ((i = val & ~0x3fff)) val = (val ^ (i >> 12)) & 0x3fff;
  }
  return val;
}

int TypeEqual(Type type1, Type type2) {
  if (type1 == NULL && type2 == NULL) return true;
  if (type1 == NULL || type2 == NULL) return false;
  if (type1->kind != type2->kind) return false;
  if (type1->kind == BASIC) {
    if (type1->u.basic == type2->u.basic) return true;
    else return false;
  }
  if (type1->kind == ARRAY) {
    return TypeEqual(type1->u.array.elem, type2->u.array.elem);
  }
  if (type1->kind == STRUCTURE || type1->kind == STRDEF) {
    FieldList fieldList1 = type1->u.structure;
    FieldList fieldList2 = type2->u.structure;
    if (fieldList1 == NULL && fieldList2 == NULL) assert(0);
    if (fieldList1 == NULL || fieldList2 == NULL) return false;
    for (; fieldList1 != NULL; fieldList1 = fieldList1->tail, fieldList2 = fieldList2->tail) {
      if (fieldList2 == NULL) return false;
      if (!TypeEqual(fieldList1->type, fieldList2->type)) return false;
    }
    if (fieldList2 == NULL) return true;
    else return false;
  }
  if (type1->kind == FUNCTION) {
    FieldList fieldList1 = type1->u.func.params;
    FieldList fieldList2 = type2->u.func.params;
    if (type1->u.func.paramNum != type2->u.func.paramNum) return false;
    if (!TypeEqual(type1->u.func.funcType, type2->u.func.funcType)) return false;
    if (type1->u.func.paramNum == 0) return true;
    for (int i = 0; i < type1->u.func.paramNum; i++) {
      if (!TypeEqual(fieldList1->type, fieldList2->type)) return false;
      fieldList1 = fieldList1->tail;
      fieldList2 = fieldList2->tail;
    }
    return true;
  }
  assert(0);
}

//将fieldList插入到HashTable中，如果没变化，返回false
int HashTableInsert(FieldList fieldList) {
  if (fieldList == NULL) return false;
  char *name = fieldList->name;
  unsigned key = hash_pjw(name);

  int test = 0;//怕真没地方
  while (1) {
    if (HashTable[key] == NULL) {
      HashTable[key] = fieldList;
      return true;
    }//见缝就插
    if (!strcmp(HashTable[key]->name, fieldList->name)) {
      if (HashTable[key]->type->kind == STRDEF) return false;
      FieldList field = HashTable[key];
      return true;//检测到其实是插过了
    }
    key = (key + DIFF) % HASHSIZE;
    if (++test > 100) {
      printf("No way to hash\n");
      return false;
    }
  }
}

FieldList getVarOrDec(char *name) {
  if (name == NULL) assert(0);
  unsigned int key = hash_pjw(name);
  FieldList fieldList = HashTable[key];
  while (fieldList != NULL) {
    if (!strcmp(name, fieldList->name)) return fieldList;
    key = (key + DIFF) % HASHSIZE;
    fieldList = HashTable[key];
  }
  return NULL;
}

//High-level Definitions
//Program:        ExtDefList
void Program(Node *root) {
  if (root == NULL) return;
  if (!strcmp(root->child[0]->type, "ExtDefList")) {
    ExtDefList(root->child[0]);
  }
}

//ExtDefList:     ExtDef ExtDefList |   \empty
void ExtDefList(Node *node) {
  if (node == NULL) return;
  if (node->childnum == 2) {
    ExtDef(node->child[0]);
    ExtDefList(node->child[1]);
  }
}

//ExtDef:     Specifier ExtDecList SEMI 全局变量的定义
//|           Specifier SEMI            结构体的定义
//|           Specifier FunDec CompSt   函数的定义
//|           Specifier FunDec SEMI     函数的声明
void ExtDef(Node *node) {
  Type specifier = Specifier(node->child[0]);//见到Specifier 以后的都带着type实参
  if (!strcmp(node->child[1]->type, "ExtDecList")) {
    ExtDecList(node->child[1], specifier);
  }
  if (!strcmp(node->child[1]->type, "FunDec")) {
      FunDec(node->child[1], specifier, 1);
      CompSt(node->child[2], specifier);
  }
}

//ExtDecList:     VarDec                  一个变量的定义
//|               VarDec COMMA ExtDecList 多个变量的定义
void ExtDecList(Node *node, Type type) {
  FieldList fieldList = VarDec(node->child[0], type);
  assert(HashTableInsert(fieldList));
  if (node->childnum == 3) ExtDecList(node->child[2], type);
}

//Specifiers

//Specifier:      TYPE              定义类型
//|               StructSpecifier   结构体定义符
Type Specifier(Node *node) {
  if (!strcmp(node->child[0]->type, "TYPE")) {
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = BASIC;
    type->u.basic = INT_TYPE;
    return type;
  }
  if (!strcmp(node->child[0]->type, "StructSpecifier")) {
    Type type = StructSpecifier(node->child[0]);
    return type;
  }
  assert(0);
}

//StructSpecifier:STRUCT OptTag LC DefList RC 一个结构体的定义
//    |           STRUCT Tag                  一个结构体变量的定义
Type StructSpecifier(Node *node) {
  //定义一个结构体
  if (node->childnum == 5) {
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = STRUCTURE;
    type->u.structure = NULL;
    FieldList fieldList = (FieldList) malloc(sizeof(struct FieldList_));
    type->u.structure = fieldList;
    Node *defList = node->child[3];
    while (defList != NULL) {
      Node *def = defList->child[0];
      defList = defList->child[1];
      //Def:            Specifier DecList SEMI
      Type specifier = Specifier(def->child[0]);
      Node *declist = def->child[1];
      //DecList:        Dec     |     Dec COMMA DecList
      while (declist->childnum != 1) {
        fieldList->tail = Dec(declist->child[0], specifier, 1);
        fieldList = fieldList->tail;
        declist = declist->child[2];
      }
      fieldList->tail = Dec(declist->child[0], specifier, 1);
      fieldList = fieldList->tail;
    }
    type->u.structure = type->u.structure->tail;
    if (node->child[1] != NULL) OptTag(node->child[1], type);
    assert(type->kind == STRUCTURE);
    return type;
  }

  //定义一个结构体的变量
  if (!strcmp(node->child[1]->type, "Tag")) {
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = STRUCTURE;
    char *name = node->child[1]->child[0]->content;
    FieldList fieldList = getVarOrDec(name);
      type->u.structure = fieldList->type->u.structure;
      return type;

  }
  assert(0);
}

//OptTag:         ID      一个变量名
//  |             empty
void OptTag(Node *node, Type type) {
  if (node == NULL) return;
  FieldList fieldList = (FieldList) malloc(sizeof(struct FieldList_));
  FieldList field = getVarOrDec(node->child[0]->content);

  Type _type = (Type) malloc(sizeof(struct Type_));
  fieldList->type = _type;
  fieldList->name = node->child[0]->content;
  fieldList->type->kind = STRDEF;
  fieldList->type->u.structure = type->u.structure;
  assert(HashTableInsert(fieldList));
  //fieldList->type->kind = STRUCTURE;//只有OptTag是STRDEF，注意，传的参数是深拷贝
}

//Declarators

//VarDec:         ID                单个变量的定义
//|               VarDec LB INT RB  数组变量的定义
FieldList VarDec(Node *node, Type type) {
  int depth = 0;
  Node *tmp = node;
  FieldList fieldList = (FieldList) malloc(sizeof(struct FieldList_));//见到ID

  while (strcmp(tmp->child[0]->type, "ID") != 0) {
    //不是ID，说明是数组嵌套
    depth++;
    tmp = tmp->child[0];
  }
  assert(!strcmp(tmp->child[0]->type, "ID"));
  fieldList->name = tmp->child[0]->content;
  if (depth == 0) {//就是一个普通变量
    fieldList->type = type;
    return fieldList;
  }
  //要把数组类型分析出来
  Node *tmp2 = node;//越上层的数组INT越是在链表后面
  Type last_type = type;
  for (int i = 0; i < depth; i++) {
    Type tmp_type = (Type) malloc(sizeof(struct Type_));
    tmp_type->kind = ARRAY;
    tmp_type->u.array.size = atoi(tmp2->child[2]->content);
    tmp_type->u.array.elem = last_type;
    last_type = tmp_type;
    tmp2 = tmp2->child[0];
  }
  fieldList->type = last_type;
  return fieldList;
}

//FunDec:     ID LP VarList RP  函数签名的定义
//|           ID LP RP          没有参数

//VarList:    ParamDec COMMA VarList  函数实参
//|           ParamDec                一个实参
//ParamDec:   Specifier VarDec        一个实参
void FunDec(Node *node, Type type, int defined) {
  Node *id = node->child[0];
  Node *varlist = (node->childnum == 4) ? node->child[2] : NULL;
  FieldList fieldList = (FieldList) malloc(sizeof(struct FieldList_));
  Type func_type = (Type) malloc(sizeof(struct Type_));
  func_type->kind = FUNCTION;
  func_type->u.func.funcType = type;
  func_type->u.func.paramNum = 0;
  func_type->u.func.params = NULL;
  func_type->u.func.defined = defined;
  func_type->u.func.lineno = node->lineno;
  fieldList->name = id->content;
  fieldList->type = func_type;
  if (varlist != NULL) {//配置函数参数
    int paramNum = 0;
    FieldList tmp_head = (FieldList) malloc(sizeof(struct FieldList_));
    fieldList->type->u.func.params = tmp_head;
    while (varlist->childnum != 1) {
      Node *paramDec = varlist->child[0];
      varlist = varlist->child[2];
      paramNum++;
      Type specifier = Specifier(paramDec->child[0]);
      tmp_head->tail = VarDec(paramDec->child[1], specifier);
      assert(HashTableInsert(tmp_head->tail));

      tmp_head = tmp_head->tail;
    }
    tmp_head->tail = VarDec(varlist->child[0]->child[1], Specifier(varlist->child[0]->child[0]));
    assert(HashTableInsert(tmp_head->tail));
    fieldList->type->u.func.params = fieldList->type->u.func.params->tail;
    fieldList->type->u.func.paramNum = ++paramNum;
  }
  FieldList func = getVarOrDec(fieldList->name);
  assert(HashTableInsert(fieldList));
}

//Statements

//CompSt:         LC DefList StmtList RC  函数的内容先是定义，后是赋值
void CompSt(Node *node, Type type) {
  DefList(node->child[1]);
  StmtList(node->child[2], type);
}

//StmtList:       Stmt StmtList           语句集合
//|               empty
void StmtList(Node *node, Type type) {
  while (node != NULL) {
    Stmt(node->child[0], type);
    node = node->child[1];
  }
}

//Stmt:           Exp SEMI
//    |           RETURN Exp SEMI
//    |           CompSt
//    |           IF LP Exp RP Stmt %prec LOWER_THAN_ELSE
//    |           IF LP Exp RP Stmt ELSE Stmt
//    |           WHILE LP Exp RP Stmt
void Stmt(Node *node, Type type) {
  Node *first = node->child[0];
  if (!strcmp(first->type, "Exp")) {
    Exp(first);
  } else if (!strcmp(first->type, "CompSt")) {
    CompSt(first, type);
  } else if (!strcmp(first->type, "RETURN")) {
    Type right = Exp(node->child[1]);
  } else {
    Type cond = Exp(node->child[2]);
    Stmt(node->child[4], type);
    if (node->childnum == 7) Stmt(node->child[6], type);
  }
}

//Local Definitions

//DefList:        Def DefList           局部变量的定义
//|               empty
void DefList(Node *node) {
  while (node != NULL) {
    Def(node->child[0]);
    node = node->child[1];
  }
}

//Def:            Specifier DecList SEMI 与全局类似
void Def(Node *node) {
  Type specifier = Specifier(node->child[0]);
  DecList(node->child[1], specifier);
}

//DecList:        Dec                   与全局类似
//|               Dec COMMA DecList
void DecList(Node *node, Type type) {
  while (node->childnum != 1) {
    Dec(node->child[0], type, 0);
    node = node->child[2];
  }
  Dec(node->child[0], type, 0);
}

//Dec:            VarDec                还是变量定义
//|               VarDec ASSIGNOP Exp   变量定义能直接赋值
FieldList Dec(Node *node, Type type, int isStruct) {
  FieldList fieldList = VarDec(node->child[0], type);
  if (node->childnum == 3) {
    Type right = Exp(node->child[2]);
  }
  assert(HashTableInsert(fieldList));
  return fieldList;
}

//Expressions

//Exp:            1Exp ASSIGNOP Exp
//    |           2Exp AND Exp  a&b
//    |           3Exp OR Exp  a|b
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
Type Exp(Node *node) {
  if (node->childnum == 1) {//16
    Node *first = node->child[0];
    if (!strcmp(first->type, "ID")) {
      FieldList fieldList = getVarOrDec(first->content);
      return fieldList->type;
    }
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = BASIC;
    type->u.basic = INT_TYPE;
    return type;
  }
  if (!strcmp(node->child[1]->type, "ASSIGNOP")) {//1
    Node *exp1 = node->child[0];
    Node *exp2 = node->child[2];
    Type type1 = Exp(exp1);
    Type type2 = Exp(exp2);
    return type1;
  }
  Node *bop = node->child[1];//2-8
  if (!strcmp(bop->type, "AND") || !strcmp(bop->type, "OR") || !strcmp(bop->type, "RELOP")) {//2-4
    Node *exp1 = node->child[0];
    Node *exp2 = node->child[2];
    Type type1 = Exp(exp1);
    Type type2 = Exp(exp2);
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = BASIC;
    type->u.basic = INT_TYPE;
    return type;
  }
  if (!strcmp(bop->type, "PLUS") || !strcmp(bop->type, "MINUS") || !strcmp(bop->type, "STAR") ||
      !strcmp(bop->type, "DIV")) {//5-8
    Node *exp1 = node->child[0];
    Node *exp2 = node->child[2];
    Type type1 = Exp(exp1);
    Type type2 = Exp(exp2);
    return type1;
  }
  Node *op = node->child[0];//9-11
  if (!strcmp(op->type, "LP") || !strcmp(op->type, "MINUS") || !strcmp(op->type, "NOT")) return Exp(node->child[1]);
  if (!strcmp(node->child[0]->type, "ID")) {//12-13
    FieldList fieldList = getVarOrDec(node->child[0]->content);
    Type param_type = (Type) malloc(sizeof(struct Type_));
    if (!strcmp(node->child[2]->type, "Args")) {//参数匹配问题
      Node *Args = node->child[2];
      int paramNum = 0;
      FieldList tmp = (FieldList) malloc(sizeof(struct FieldList_));
      param_type->u.func.params = tmp;
      while (1) {
        Type type = Exp(Args->child[0]);
        FieldList pFieldList = (FieldList) malloc(sizeof(struct FieldList_));
        pFieldList->name = "param";
        pFieldList->type = type;
        paramNum++;
        tmp->tail = pFieldList;
        tmp = tmp->tail;
        if (Args->childnum == 1) break;
        else Args = Args->child[2];
      }
      param_type->u.func.params = param_type->u.func.params->tail;
      param_type->u.func.paramNum = paramNum;
    }
    Type type = fieldList->type;
    param_type->kind = FUNCTION;
    param_type->u.func.funcType = type->u.func.funcType;
    return type->u.func.funcType;
  }
  if (!strcmp(node->child[1]->type, "LB")) {//14
    Node *exp = node->child[0];
    Node *index = node->child[2];
    Type type1 = Exp(exp);
    Type type2 = Exp(index);
    if (type1 == NULL) return NULL;
    return type1->u.array.elem;
  }
  if (!strcmp(node->child[1]->type, "DOT")) {//15
    Node *exp = node->child[0];
    Type type = Exp(exp);
    FieldList fieldList = type->u.structure;
    char *fieldname = node->child[2]->content;
    while (fieldList != NULL) {
      if (!strcmp(fieldList->name, fieldname)) return fieldList->type;
      fieldList = fieldList->tail;
    }
  }
  assert(0);
}
//Args:           Exp COMMA Args        ???
//    |           Exp
