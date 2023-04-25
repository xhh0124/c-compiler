#include "semantic.h"

int func_varlist = 0;

void PrintSymbolTable() {
  int d = 0;
  for (int i = 0; i < HASHSIZE; i++) {
    if (HashTable[i] != NULL) {
      FieldList fieldList = HashTable[i];
      printf("No.%d: name:%s\t type:%d(No.%d)\n", d++, fieldList->name, fieldList->type->kind, i);
      for (int j = 0; j < SCOPESIZE; j++) {
        if (fieldList->scope[j].valid == 1) {
          if (fieldList->scope[j].type->kind == STRDEF) {
            printf("scope id:Global,parent id:Global,type:STRDEF\n");
            for (int i = 0; i < SCOPESIZE; i++) assert(fieldList->scope[j].type->kind == STRDEF);
            break;
          }
          printf("scope id:%d,parent id:%d,type:%d\n", j,
                 (fieldList->scope[j].current == GlobalScope) ? -1 : fieldList->scope[j].current->parent->id,
                 fieldList->scope[j].type->kind);
        }
      }
      printf("\n");
    }
  }
}

void SyntaxInit() {
  for (int i = 0; i < HASHSIZE; i++) {
    HashTable[i] = NULL;
  }
  Scopeid = 0;
  GlobalScope = (scope) malloc(sizeof(struct scope_));
  CurrentScope = (scope) malloc(sizeof(struct scope_));
  GlobalScope->id = Scopeid;
  GlobalScope->parent = NULL;
  GlobalScope->pid = -1;
  CurrentScope = GlobalScope;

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
  read->scope[0] = (struct Variable) {
          .type=readtype,
          .valid=1,
          .current=GlobalScope
  };

  FieldList write = (FieldList) malloc(sizeof(struct FieldList_));
  write->name = "write";
  Type writetype = (Type) malloc(sizeof(struct Type_));
  FieldList writeparam = (FieldList) malloc(sizeof(struct FieldList_));
  writeparam->name = "writeparammm";
  writeparam->type = inttype;
  writeparam->scope[0] = (struct Variable) {
          .type=inttype,
          .valid=1,
          .current=GlobalScope
  };
  *writetype = (struct Type_) {
          .kind=FUNCTION,
          .u.func.params=writeparam,
          .u.func.paramNum=1,
          .u.func.defined=1,
          .u.func.funcType=inttype,
          .u.func.lineno=-1
  };
  write->type = writetype;
  write->scope[0] = (struct Variable) {
          .type=writetype,
          .valid=1,
          .current=GlobalScope
  };
  assert(HashTableInsert(writeparam) && HashTableInsert(read) && HashTableInsert(write));
}

void NewScope() {
  scope sc = (scope) malloc(sizeof(struct scope_));
  sc->id = ++Scopeid;
  sc->pid = CurrentScope->id;
  sc->parent = CurrentScope;
  CurrentScope = sc;
}

void DeleteScope() {
  CurrentScope = CurrentScope->parent;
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
  if (type1->kind == ERROR || type2->kind == ERROR) {
    DEBUG(careful);
    return true;
  }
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
    if (fieldList->type->kind == FUNCTION) {//函数会有声明定义的问题
      if (!strcmp(HashTable[key]->name, fieldList->name)) {
        if (HashTable[key]->type->u.func.defined == 0 && fieldList->type->u.func.defined == 1) {
          HashTable[key] = fieldList;
          return true;//好像无所谓
        }
      }
    }
    if (!strcmp(HashTable[key]->name, fieldList->name)) {
      if (HashTable[key]->type->kind == STRDEF) return false;
      FieldList field = HashTable[key];
      if (func_varlist == 1 && field->scope[CurrentScope->pid].valid == 1) return false;
      if (field->scope[CurrentScope->id].valid == 1) return false;
      field->scope[CurrentScope->id].current = CurrentScope;
      field->scope[CurrentScope->id].valid = 1;
      field->scope[CurrentScope->id].type = fieldList->type;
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
    if (!strcmp(name, fieldList->name)) {
      scope tmp = CurrentScope;
      while (tmp != NULL) {
        if (fieldList->scope[tmp->id].valid == 1) {
          fieldList->type = fieldList->scope[tmp->id].type;
          return fieldList;
        }
        tmp = tmp->parent;
      }
      return NULL;
    }
    key = (key + DIFF) % HASHSIZE;
    fieldList = HashTable[key];
  }
  return NULL;
}

//High-level Definitions
//Program:        ExtDefList
void Program(Node *root) {
  if (root == NULL) return;
  assert(root->child[0]);
  assert(root->childnum == 1);
  if (!strcmp(root->child[0]->type, "ExtDefList")) {
    ExtDefList(root->child[0]);
  }
  for (int i = 0; i < HASHSIZE; i++) {
    if (HashTable[i] != NULL) {
      FieldList fieldList = HashTable[i];
      if (fieldList->type->kind == FUNCTION)
        if (fieldList->type->u.func.defined == 0)
          printf("Error type 18 at Line %d: Undefined function \"%s\".\n", fieldList->type->u.func.lineno,
                 fieldList->name);
    }
  }
  //PrintSymbolTable();
}

//ExtDefList:     ExtDef ExtDefList |   \empty
void ExtDefList(Node *node) {
  if (node == NULL) return;
  assert(node->childnum == 2 || node->childnum == 0);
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
    NewScope();
    if (!strcmp(node->child[2]->type, "SEMI"))
      FunDec(node->child[1], specifier, 0);
    else {
      FunDec(node->child[1], specifier, 1);
      func_varlist = 1;
      CompSt(node->child[2], specifier);
      func_varlist = 0;
    }
    DeleteScope();
  }
}

//ExtDecList:     VarDec                  一个变量的定义
//|               VarDec COMMA ExtDecList 多个变量的定义
void ExtDecList(Node *node, Type type) {
  FieldList fieldList = VarDec(node->child[0], type);
  if (!HashTableInsert(fieldList)) {
    printf("Error type 3 at Line %d: Redefined variable %s.\n", node->child[0]->lineno, fieldList->name);
  }
  if (node->childnum == 3) ExtDecList(node->child[2], type);
}

//Specifiers

//Specifier:      TYPE              定义类型
//|               StructSpecifier   结构体定义符
Type Specifier(Node *node) {
  if (!strcmp(node->child[0]->type, "TYPE")) {
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = BASIC;
    if (!strcmp(node->child[0]->content, "float")) {
      type->u.basic = FLOAT_TYPE;
    } else type->u.basic = INT_TYPE;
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
    NewScope();
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = STRUCTURE;
    type->u.structure = NULL;
    FieldList fieldList = (FieldList) malloc(sizeof(struct FieldList_));
    //fieldList->scope[CurrentScope->id].current = GlobalScope;
    //fieldList->scope[CurrentScope->id].valid = 1;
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
        if (declist->child[0]->childnum != 1)
          printf("Error type 15 at Line %d: Variable %s is initialized in struct.\n", def->lineno,
                 fieldList->tail->name);
        fieldList = fieldList->tail;
        declist = declist->child[2];
      }
      fieldList->tail = Dec(declist->child[0], specifier, 1);
      if (declist->child[0]->childnum != 1)
        printf("Error type 15 at Line %d: Variable %s is initialized in struct.\n", def->lineno,
               fieldList->tail->name);
      fieldList = fieldList->tail;
    }
    type->u.structure = type->u.structure->tail;
    DeleteScope();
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
    if (fieldList == NULL) {//没有这个结构体
      printf("Error type 17 at Line %d: Undefined structure \"%s\".\n", node->child[1]->child[0]->lineno, name);
      return errorType();
    } else {
      type->u.structure = fieldList->type->u.structure;
      return type;
    }
  }
  assert(0);
}

//OptTag:         ID      一个变量名
//  |             empty
void OptTag(Node *node, Type type) {
  if (node == NULL) return;
  FieldList fieldList = (FieldList) malloc(sizeof(struct FieldList_));
  FieldList field = getVarOrDec(node->child[0]->content);
  for (int i = 0; i < SCOPESIZE; i++) {
    if (field == NULL) break;
    if (field->scope[i].valid == 1) {
      printf("Error type 16 at Line %d: Duplicated name \"%s\".\n", node->child[0]->lineno, field->name);
      return;//防止结构体与其他名字重复
    }
  }
  assert(GlobalScope->id == 0);
  Type _type = (Type) malloc(sizeof(struct Type_));
  fieldList->type = _type;
  fieldList->name = node->child[0]->content;
  fieldList->type->kind = STRDEF;
  fieldList->type->u.structure = type->u.structure;

  for (int i = 0; i < SCOPESIZE; i++) {
    if (fieldList == NULL) break;
    fieldList->scope[i].current = GlobalScope;
    fieldList->scope[i].valid = 1;
    fieldList->scope[i].type = _type;
  }//结构体定义名是全局的，且不允许重复，所以要占坑
  if (!HashTableInsert(fieldList)) {
    printf("Error type 16 at Line %d: Duplicated name \"%s\".\n", node->child[0]->lineno, fieldList->name);
  }
  //fieldList->type->kind = STRUCTURE;//只有OptTag是STRDEF，注意，传的参数是深拷贝
}

//Declarators

//VarDec:         ID                单个变量的定义
//|               VarDec LB INT RB  数组变量的定义
FieldList VarDec(Node *node, Type type) {
  int depth = 0;
  Node *tmp = node;
  FieldList fieldList = (FieldList) malloc(sizeof(struct FieldList_));//见到ID
  fieldList->scope[CurrentScope->id].current = CurrentScope;
  fieldList->scope[CurrentScope->id].valid = 1;

  while (strcmp(tmp->child[0]->type, "ID") != 0) {
    //不是ID，说明是数组嵌套
    depth++;
    tmp = tmp->child[0];
  }
  assert(!strcmp(tmp->child[0]->type, "ID"));
  fieldList->name = tmp->child[0]->content;
  if (depth == 0) {//就是一个普通变量
    fieldList->type = type;
    fieldList->scope[CurrentScope->id].type = type;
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
  fieldList->scope[CurrentScope->id].type = last_type;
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
  assert(CurrentScope->parent == GlobalScope);
  fieldList->scope[CurrentScope->pid].current = CurrentScope->parent;//函数名作用域是Global
  fieldList->scope[CurrentScope->pid].valid = 1;
  fieldList->scope[CurrentScope->pid].type = func_type;
  if (varlist != NULL) {//配置函数参数
    int paramNum = 0;
    FieldList tmp_head = (FieldList) malloc(sizeof(struct FieldList_));
    tmp_head->scope[CurrentScope->id].current = CurrentScope;
    tmp_head->scope[CurrentScope->id].valid = 1;
    tmp_head->scope[CurrentScope->id].type = type;
    fieldList->type->u.func.params = tmp_head;
    while (varlist->childnum != 1) {
      Node *paramDec = varlist->child[0];
      varlist = varlist->child[2];
      paramNum++;
      Type specifier = Specifier(paramDec->child[0]);
      tmp_head->tail = VarDec(paramDec->child[1], specifier);
      if (defined)
        if (!HashTableInsert(tmp_head->tail)) {
          printf("Error type 3 at Line %d: Redefined variable \"%s\".\n", varlist->lineno, tmp_head->tail->name);
        }
      tmp_head = tmp_head->tail;
    }
    tmp_head->tail = VarDec(varlist->child[0]->child[1], Specifier(varlist->child[0]->child[0]));
    if (defined)
      if (!HashTableInsert(tmp_head->tail)) {
        printf("Error type 3 at Line %d: Redefined variable \"%s\".\n", varlist->lineno, tmp_head->tail->name);
      }
    fieldList->type->u.func.params = fieldList->type->u.func.params->tail;
    fieldList->type->u.func.paramNum = ++paramNum;
  }
  FieldList func = getVarOrDec(fieldList->name);
  if (func != NULL) {//TODO 重复定义和声明不匹配谁的优先级高?
    if (func->type->u.func.defined == 1 && fieldList->type->u.func.defined == 1) {
      printf("Error type 4 at Line %d: Redefined function \"%s\".\n", node->lineno, fieldList->name);
    } else if (!TypeEqual(func->type, fieldList->type)) {
      printf("Error type 19 at Line %d: Inconsistent declaration of function \"%s\".\n", node->lineno, func->name);
    } else if (defined == 1) HashTableInsert(fieldList);//TODO 产生错误的时候要不要覆盖成新的?
  } else HashTableInsert(fieldList);
}

//Statements

//CompSt:         LC DefList StmtList RC  函数的内容先是定义，后是赋值
void CompSt(Node *node, Type type) {
  NewScope();
  DefList(node->child[1]);
  StmtList(node->child[2], type);
  DeleteScope();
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
    if (!TypeEqual(type, right)) {
      printf("Error type 8 at Line %d: Type mismatched for return.\n", node->lineno);
    }
  } else {
    Type cond = Exp(node->child[2]);
    if (cond->u.basic != INT_TYPE) printf("Error type 7 at Line %d: Error in if or while.\n", node->lineno);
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
    if (!TypeEqual(right, fieldList->type)) {
      printf("Error type 5 at Line %d: mismatch in assignment.\n", node->lineno);
    }
  }
  if (!HashTableInsert(fieldList)) {
    if (isStruct) printf("Error type 15 at Line %d: Redefined field \"%s\".\n", node->lineno, fieldList->name);
    else printf("Error type 3 at Line %d: Redefined variable \"%s\".\n", node->lineno, fieldList->name);
  }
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
      if (fieldList == NULL) {
        printf("Error type 1 at Line %d: Undefined variable \"%s\".\n", node->lineno, node->child[0]->content);
        return errorType();
      }
      return fieldList->type;
    }
    Type type = (Type) malloc(sizeof(struct Type_));
    type->kind = BASIC;
    type->u.basic = (!strcmp(first->type, "INT")) ? INT_TYPE : FLOAT_TYPE;
    return type;
  }
  if (!strcmp(node->child[1]->type, "ASSIGNOP")) {//1
    Node *exp1 = node->child[0];
    Node *exp2 = node->child[2];
    int error = 1;
    if (exp1->childnum == 1 && !strcmp(exp1->child[0]->type, "ID")) error = 0;
    if (exp1->childnum == 3 && !strcmp(exp1->child[1]->type, "DOT")) error = 0;
    if (exp1->childnum == 4 && !strcmp(exp1->child[2]->type, "Exp")) error = 0;
    if (error)
      printf("Error type 6 at Line %d: The left-hand side of an assignment must be a right variable.\n", exp1->lineno);
    Type type1 = Exp(exp1);
    Type type2 = Exp(exp2);
    if (!TypeEqual(type1, type2)) {
      printf("Error type 5 at Line %d: mismatch in assignment.\n", node->lineno);
      return errorType();
    } else return type1;
  }
  Node *bop = node->child[1];//2-8
  if (!strcmp(bop->type, "AND") || !strcmp(bop->type, "OR") || !strcmp(bop->type, "RELOP")) {//2-4
    Node *exp1 = node->child[0];
    Node *exp2 = node->child[2];
    Type type1 = Exp(exp1);
    Type type2 = Exp(exp2);
    if (!TypeEqual(type1, type2)) {
      printf("Error type 7 at Line %d: mismatch in operands\n", node->lineno);
      return errorType();
    }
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
    if (!TypeEqual(type1, type2)) {
      printf("Error type 7 at Line %d: mismatch in operands\n", node->lineno);
      return errorType();
    }
    return type1;
  }
  Node *op = node->child[0];//9-11
  if (!strcmp(op->type, "LP") || !strcmp(op->type, "MINUS") || !strcmp(op->type, "NOT")) return Exp(node->child[1]);
  if (!strcmp(node->child[0]->type, "ID")) {//12-13
    FieldList fieldList = getVarOrDec(node->child[0]->content);
    if (fieldList == NULL) {
      printf("Error type 2 at Line %d: Undefined function \"%s\".\n", node->lineno, node->child[0]->content);
      return errorType();
    }
    if (fieldList->type->kind != FUNCTION) {
      printf("Error type 11 at Line %d: \"%s\" is not a function.\n", node->child[0]->lineno, fieldList->name);
      return errorType();
    }
    Type param_type = (Type) malloc(sizeof(struct Type_));
    if (!strcmp(node->child[2]->type, "Args")) {//参数匹配问题
      Node *Args = node->child[2];
      int paramNum = 0;
      FieldList tmp = (FieldList) malloc(sizeof(struct FieldList_));
      //fieldList->scope[CurrentScope->id].current = CurrentScope;
      //fieldList->scope[CurrentScope->id].valid = 1;
      param_type->u.func.params = tmp;
      while (1) {
        Type type = Exp(Args->child[0]);
        FieldList pFieldList = (FieldList) malloc(sizeof(struct FieldList_));
        pFieldList->scope[CurrentScope->id].current = CurrentScope;
        pFieldList->scope[CurrentScope->id].valid = 1;
        pFieldList->scope[CurrentScope->id].type = type;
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
    if (!TypeEqual(type, param_type)) {
      printf("Error type 9 at Line %d: Params wrongs in function \"%s\".\n", node->lineno, node->child[0]->content);
      return errorType();
    } else return type->u.func.funcType;
  }
  if (!strcmp(node->child[1]->type, "LB")) {//14
    Node *exp = node->child[0];
    Node *index = node->child[2];
    Type type1 = Exp(exp);
    Type type2 = Exp(index);
    if (type1 == NULL) return NULL;
    if (type1->kind != ARRAY) {
      printf("Error type 10 at Line %d: \"%s\" is not an array.\n", node->lineno, exp->child[0]->content);
      return errorType();
    }
    if (type2->kind != BASIC || type2->u.basic != INT_TYPE) {
      printf("Error type 12 at Line %d: array index is not an integer.\n", node->lineno);
      return errorType();
    }
    return type1->u.array.elem;
  }
  if (!strcmp(node->child[1]->type, "DOT")) {//15
    Node *exp = node->child[0];
    Type type = Exp(exp);
    if (type->kind != STRUCTURE) {
      printf("Error type 13 at Line %d: Illegal use of \".\" in variable \"%s\"\n", node->lineno,
             exp->child[0]->content);
      return errorType();
    }
    FieldList fieldList = type->u.structure;
    char *fieldname = node->child[2]->content;
    while (fieldList != NULL) {
      if (!strcmp(fieldList->name, fieldname)) return fieldList->type;
      fieldList = fieldList->tail;
    }
    printf("Error type 14 at Line %d: Non-existent field \"%s\".\n", node->lineno, node->child[2]->content);
    return errorType();
  }
  assert(0);
}
//Args:           Exp COMMA Args        ???
//    |           Exp
