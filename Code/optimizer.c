#include "optimizer.h"

/*LABELCODE, FUNCCODE,
ASSIGN, ADD, SUB, MUL, DIV,
ADDRTOLEFT, STARTOLEFT, STARFROMLEFT,
GOTO, IFGOTO, RETURN, DEC, READ, WRITE*/

#define is_NAC 11114514
#define is_UNDEF 22114514
extern int change;

void initialize(int kind) {
  if (kind == 1) {
    for (int i = 1; i <= bbindex; i++) {
      BB bb = bbs[i];
      bb->constin = (int *) malloc(sizeof(int) * varNum);
      bb->constout = (int *) malloc(sizeof(int) * varNum);
      for (int j = 0; j < varNum; j++) {
        bb->constin[j] = is_UNDEF;
        bb->constout[j] = is_UNDEF;
      }//NewInitialFact
    }
    BB entry = bbs[1];
    for (int i = 0; i < varNum; i++) {
      entry->constin[i] = is_NAC;
      entry->constout[i] = is_NAC;
    }//NewBoundaryFact
  } else if (kind == 0) {
    for (int i = 1; i <= bbindex; i++) {
      BB bb = bbs[i];
      bb->livein = (int *) malloc(sizeof(int) * varNum);
      bb->liveout = (int *) malloc(sizeof(int) * varNum);
      for (int j = 0; j < varNum; j++) {
        bb->livein[j] = 0;
        bb->liveout[j] = 0;//初始化全为空集
      }
    }
  } else if (kind == 2) {
    for (int i = 1; i <= bbindex; i++) {
      BB bb = bbs[i];
      bb->exprin = (int *) malloc(sizeof(int) * varNum);
      bb->exprout = (int *) malloc(sizeof(int) * varNum);
      for (int j = 0; j < varNum; j++) {
        bb->exprin[j] = 1;
        bb->exprout[j] = 1;//初始化全为全集
      }
    }
    BB entry = bbs[1];
    for (int i = 0; i < varNum; i++) {
      entry->exprin[i] = 0;
      entry->exprout[i] = 0;
    }//NewBoundaryFact
  }
}

int getindex(Operand op) {
  if (op->kind == CONSTATNT) return -1;
  //printf("%d\n",op->kind);
  assert(op->kind == TTMP || op->kind == VARIABLE);
  if (op->kind == TTMP) return op->value - 1;
  else return tmax + op->value - 1;
}

void ConstantPropogation() {
  initialize(1);
  int flag = 0;
  do {
    flag = 0;
    for (int i = 1; i <= bbindex; i++) {
      BB bb = bbs[i];
      if (bb->succ[0] != -1) {//不是Exit
        for (int j = 0; j < bb->prednum; j++) {
          BB pred = bbs[bb->pred[j]];
          meetInto(pred->constout, bb->constin);
        }
        if (transferNode(bb, bb->constin, bb->constout)) flag = 1;
      }
    }
  } while (flag == 1);
  //开始修改代码
  for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    InterCode stmt = Codes[bb->code_e];
    if (stmt->kind == ASSIGN || stmt->kind == ADD || stmt->kind == SUB || stmt->kind == MUL ||
        stmt->kind == DIV) {
      Operand result = stmt->result;
      int index = getindex(result);
      if (bb->constout[index] != is_NAC && bb->constout[index] != is_UNDEF) {
        if (!(stmt->kind == ASSIGN && stmt->arg1->kind == CONSTATNT)) change = 1;
        stmt->kind = ASSIGN;
        stmt->arg1->kind = CONSTATNT;
        stmt->arg1->value = bb->constout[index];
        stmt->arg2 = NULL;
      }
    }//这是对结果的优化,还可以对一个操作符进行优化
    if (stmt->kind == ADD || stmt->kind == SUB || stmt->kind == MUL || stmt->kind == DIV) {
      Operand op1 = stmt->arg1;
      Operand op2 = stmt->arg2;
      int index1 = getindex(op1), index2 = getindex(op2);
      if (op1->kind != CONSTATNT) {
        if (bb->constout[index1] != is_NAC && bb->constout[index1] != is_UNDEF) {
          stmt->arg1->kind = CONSTATNT;
          stmt->arg1->value = bb->constout[index1];
          change = 2;
        }
      }
      if (op2->kind != CONSTATNT) {
        if (bb->constout[index2] != is_NAC && bb->constout[index2] != is_UNDEF) {
          stmt->arg2->kind = CONSTATNT;
          stmt->arg2->value = bb->constout[index2];
          change = 3;
        }
      }
    }
  }
  /*for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    free(bb->constin);
    free(bb->constout);
  }*/
}

int copy(int *in, int *out) {
  int flag = 0;
  for (int i = 0; i < varNum; i++)
    if (in[i] != out[i]) {
      flag = 1;
      out[i] = in[i];
    }
  return flag;
}

int meetValue(int v1, int v2) {
  if (v1 == is_NAC || v2 == is_NAC) return is_NAC;
  else if (v1 == is_UNDEF) return v2;
  else if (v2 == is_UNDEF) return v1;
  else if (v1 == v2) return v1;
  else return is_NAC;
}

void meetInto(int *fact, int *target) {
  for (int i = 0; i < varNum; i++) {
    target[i] = meetValue(fact[i], target[i]);
  }
}

/*LABELCODE, FUNCCODE,
ASSIGN, ADD, SUB, MUL, DIV,
ADDRTOLEFT, STARTOLEFT, STARFROMLEFT,
GOTO, IFGOTO, RETURN, DEC, READ, WRITE*/
int transferNode(BB node, int *in, int *out) {
  //节点转移，并返回是否修改
  //assert(node->code_e - node->code_s + 1 <= 2);
  InterCode stmt = Codes[node->code_e];
  if (!(stmt->kind == ASSIGN || stmt->kind == ADD || stmt->kind == SUB || stmt->kind == MUL || stmt->kind == DIV ||
        stmt->kind == READ /*|| stmt->kind == WRITE*/)) {
    return copy(in, out);
  }
  //我们只对ASSIGN ADD SUB MUL DIV READ WRITE尝试进行优化
  if (stmt->kind == ASSIGN) {
    Operand op = stmt->arg1;
    Operand result = stmt->result;
    int index = getindex(result), opindex = getindex(op);
    assert(index != -1);
    int tmp = out[index];
    copy(in, out);
    if (op->kind == CONSTATNT) {
      out[index] = op->value;
    } else {
      out[index] = in[opindex];
    }
    if (tmp == out[index]) return 0;
    else return 1;
  }
  if (stmt->kind == ADD || stmt->kind == SUB || stmt->kind == MUL || stmt->kind == DIV) {
    Operand op1 = stmt->arg1;
    Operand op2 = stmt->arg2;
    Operand result = stmt->result;
    int index = getindex(result), op1index = getindex(op1), op2index = getindex(op2);
    int value1, value2;
    if (op1->kind == CONSTATNT) value1 = op1->value;
    else value1 = in[op1index];
    if (op2->kind == CONSTATNT) value2 = op2->value;
    else value2 = in[op2index];
    int tmp = out[index];
    copy(in, out);
    if (value1 == is_NAC || value2 == is_NAC) out[index] = is_NAC;
    else if (value1 == is_UNDEF || value2 == is_UNDEF) out[index] = is_UNDEF;
    else {
      if (stmt->kind == ADD) out[index] = value1 + value2;
      if (stmt->kind == SUB) out[index] = value1 - value2;
      if (stmt->kind == MUL) out[index] = value1 * value2;
      if (stmt->kind == DIV) out[index] = value1 / value2;
    }
    if (tmp == out[index]) return 0;
    else return 1;
  }
  if (stmt->kind == READ) {
    Operand result = stmt->arg1;
    int index = getindex(result);
    copy(in, out);
    if (out[index] == is_NAC) return 0;
    else {
      out[index] = is_NAC;
      return 1;
    }
  }
  assert(0);
}

void Union(int *fact, int *target) {
  for (int i = 0; i < varNum; i++) {
    if (fact[i] == 1 || target[i] == 1) target[i] = 1;
    else target[i] = 0;
  }
}

void Intersec(int *fact, int *target) {
  for (int i = 0; i < varNum; i++) {
    if (fact[i] == 1 && target[i] == 1) target[i] = 1;
    else target[i] = 0;
  }
}

int transforNodeExpr(BB node, int *in, int *out) {
  int *newOut = (int *) malloc(sizeof(int) * varNum);
  copy(in, newOut);
  InterCode code = Codes[node->code_e];
  Operand redef = NULL;
  if (code->kind == ASSIGN) {
    int index = getindex(code->arg1);
    if (index != -1) {
      newOut[index] = 1;
    }
    int res = getindex(code->result);
    newOut[res] = 0;
  }
  int flag = 0;
  for (int i = 0; i < varNum; i++) {
    if (out[i] != newOut[i]) flag = 1;
    out[i] = newOut[i];
  }
  free(newOut);
  return flag;
}

int transferNodeLive(BB node, int *in, int *out) {
  int *newIn = (int *) malloc(sizeof(int) * varNum);
  copy(out, newIn);
  //assert(node->code_e - node->code_s + 1 <= 2);
  InterCode code = Codes[node->code_e];
  Operand def = NULL;
  switch (code->kind) {
    case ASSIGN:
    case ADD:
    case SUB:
    case MUL:
    case DIV:
    case ADDRTOLEFT:
    case STARTOLEFT:
    case STARFROMLEFT:
    case READ:
      if (code->kind == READ) def = code->arg1;
      else def = code->result;
      break;
    default:;
  }
  if (def != NULL) {
    assert(def->kind == TTMP || def->kind == VARIABLE);
    int index = getindex(def);
    newIn[index] = 0;
  }
  Operand use1 = NULL, use2 = NULL;
  switch (code->kind) {
    case ASSIGN:
    case WRITE:
    case ADDRTOLEFT:
    case STARFROMLEFT:
    case STARTOLEFT:
    case RETURN:
      use1 = code->arg1;
      break;
    case ADD:
    case SUB:
    case MUL:
    case DIV:
    case IFGOTO:
      use1 = code->arg1;
      use2 = code->arg2;
      break;
    default:;
  }
  if (use1 != NULL) {
    int index = getindex(use1);
    if (index != -1) newIn[index] = 1;
  }
  if (use2 != NULL) {
    int index = getindex(use2);
    if (index != -1) newIn[index] = 1;
  }
  int flag = 0;
  for (int i = 0; i < varNum; i++) {
    if (in[i] != newIn[i]) flag = 1;
    in[i] = newIn[i];
  }
  free(newIn);
  return flag;
}

void debug() {
  for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    printf("index:%d\n", bb->id);
    for (int j = 0; j < varNum; j++) {
      printf("id:%d,in:%d,out:%d\n", j, bb->livein[j], bb->liveout[j]);
    }
  }
  printf("\n");
}

void LiveVariable() {
  initialize(0);
  int flag = 0;
  do {
    flag = 0;
    for (int i = 1; i <= bbindex; i++) {
      BB bb = bbs[i];
      //if (bb->succ[0] != -1) {//不是Exit
      for (int j = 0; j <= 1; j++) {
        if (bb->succ[j] != -1) {
          //if(i==6) printf("bb->succ[j]:%d\n",bb->succ[j]);
          BB succ = bbs[bb->succ[j]];
          Union(succ->livein, bb->liveout);
        }
      }
      if (transferNodeLive(bb, bb->livein, bb->liveout)) flag = 1;
      //}
    }
    //对应的out是软件分析中的result

  } while (flag == 1);
  //debug();
}


void AvailableExpr() {
  for (int i = bbindex; i >= 1; i--) {//将加减乘除去掉
    BB bb = bbs[i];
    InterCode stmt = Codes[bb->code_e];
    if (stmt->kind == ADD || stmt->kind == SUB || stmt->kind == MUL || stmt->kind == DIV) {
      BB tmp = bb;
      Operand arg1 = stmt->arg1;
      Operand arg2 = stmt->arg2;
      while (tmp->prednum == 1 && bbs[tmp->pred[0]]->succ[1] == -1) {
        tmp = bbs[tmp->pred[0]];
        if (tmp->prednum == 0) break;
        InterCode c = Codes[tmp->code_e];
        if (c->result != NULL) {
          //printf("%d,%p,%d.%d\n", c->kind, c->result, tmp->code_e, bb->code_e);
          if ((c->result->kind == arg1->kind && c->result->value == arg1->value) ||
              (c->result->kind == arg2->kind && c->result->value == arg2->value)) {
            break;
          }
        }
        if (c->kind == stmt->kind) {
          if (stmt->arg1->kind == c->arg1->kind && stmt->arg1->value == c->arg1->value) {
            if (stmt->arg2->kind == c->arg2->kind && stmt->arg2->value == c->arg2->value) {
              Operand res = c->result;
              stmt->kind = ASSIGN;
              stmt->arg1 = res;
              change = 1;
              break;
            }
          }
        }
      }
    }
  }
  int flag = 1;
  while (flag == 1) {
    flag = 0;
    for (int i = bbindex; i >= 1; i--) {//将二次赋值去掉(配合活跃变量分析)
      BB bb = bbs[i];
      InterCode stmt = Codes[bb->code_e];
      if (stmt->kind == ASSIGN) {
        BB tmp = bb;
        while (tmp->prednum == 1 && bbs[tmp->pred[0]]->succ[1] == -1) {
          tmp = bbs[tmp->pred[0]];
          if (tmp->prednum == 0) break;
          InterCode c = Codes[tmp->code_e];
          if (c->kind == ASSIGN) {
            if (stmt->arg1->kind == c->result->kind && stmt->arg1->value == c->result->value) {
              stmt->arg1 = c->arg1;
              flag = 1;
              change = 1;
              break;
            }
          }
        }
      }
    }
  }
  /*initialize(2);
  int flag = 0;
  do {
    flag = 0;
    for (int i = 1; i <= bbindex; i++) {
      BB bb = bbs[i];
      //if (bb->succ[0] != -1) {//不是Exit
      for (int j = 0; j <= 1; j++) {
        if (bb->succ[j] != -1) {
          //if(i==6) printf("bb->succ[j]:%d\n",bb->succ[j]);
          BB succ = bbs[bb->succ[j]];
          Intersec(succ->livein, bb->liveout);
        }
      }
      if (transforNodeExpr(bb, bb->livein, bb->liveout)) flag = 1;
      //}
    }
    //对应的out是软件分析中的result
  } while (flag == 1);
  //debug();
  for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    InterCode stmt = Codes[bb->code_e];
    if (stmt->kind == ASSIGN) {
      int flag = 0;
      int index = getindex(stmt->arg1);
      if (bb->exprout[index] == 1) {
        BB tmp = bbs[bb->pred[0]];
        while (flag == 0) {
          InterCode code = Codes[tmp->code_e];
          if (code->kind == ASSIGN || code->kind == ADD || code->kind == SUB || code->kind == MUL ||
              code->kind == DIV) {
            int res = getindex(code->result);
            if (res == index) {
              flag = 1;
              stmt->kind = code->kind;
              stmt->arg1 = code->arg1;
              if (code->kind != ASSIGN) stmt->arg2 = code->arg2;
            }
          }
          if (tmp->prednum != 1) break;
          else tmp = bbs[tmp->pred[0]];
        }
      }
    }
  }*/
}

void DeadCode() {
  //无用赋值代码删除
  for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    InterCode stmt = Codes[bb->code_e];
    if (stmt->kind == ASSIGN || stmt->kind == ADD || stmt->kind == SUB || stmt->kind == MUL || stmt->kind == DIV) {
      int index = getindex(stmt->result);
      if (bb->liveout[index] == 0) {
        stmt->dead = 1;
        change = 1;
      }
    }

  }
  /*for (int i = 1; i <= Codeindex; i++) {
    if (Codes[i]->dead == 1) printf("deadcode:%d\n", i);
  }*/
}