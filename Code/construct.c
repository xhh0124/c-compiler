#include"optimizer.h"
#include<regex.h>

char *function;

void Init(char **argv) {
  function = (char *) malloc(sizeof(char) * 32);
  Dead = 0;
  bbindex = 0;
  Codeindex = 0;
  tmax = 0;
  vmax = 0;
  FILE *input = fopen(argv[1], "r");
  //FILE *output = fopen(argv[2], "w");
  //if (!input || !output) {
  //  perror(argv[2]);
  //  exit(1);
  //}
  char *buffer = (char *) malloc(64);
  while (fgets(buffer, 64, input)) {
    SetCode(buffer);
  }
  /*for (int i = 1; i <= 18; i++) {
  printf("kind:%d,arg1:%d,%d,arg2:%d,%d,result:%d,%d\n", Codes[i]->kind, Codes[i]->arg1->kind, Codes[i]->arg1->value,
         Codes[i]->arg2->kind, Codes[i]->arg2->value,
         Codes[i]->result->kind, Codes[i]->result->value);}*/
}

/*LABELCODE, FUNCCODE,
ASSIGN, ADD, SUB, MUL, DIV,
ADDRTOLEFT, STARTOLEFT, STARFROMLEFT,
GOTO, IFGOTO, RETURN, DEC, READ, WRITE*/

void InitBB() {
  //Codeindex从1开始,bbindex从1开始
  for (int i = 1; i <= Codeindex; i++) {
    BB bb = (BB) malloc(sizeof(BB_));
    bb->id = ++bbindex;
    bb->code_s = i;
    while (Codes[i]->kind == LABELCODE && i != Codeindex) i++;
    //if (Codes[i]->kind == READ) i++;
    bb->code_e = i;
    bb->code_cnt = i - bb->code_s + 1;
    bb->prednum = 0;
    bbs[bbindex] = bb;
  }
  //printf("bbindex:%d,codeindex:%d\n", bbindex, Codeindex);
  //printf("tmax:%d,vmax:%d\n", tmax, vmax);
}

void getParam(char *string, Operand *op) {
  regex_t regex;
  regmatch_t matches[1];
  int ret = regcomp(&regex, "[v|t|l|#][0-9]+", REG_EXTENDED);
  if (ret) {
    exit(10);
    return;
  }
  int opindex = 0;
  while (regexec(&regex, string, 1, matches, 0) == 0) {
    char *number = (char *) malloc(16);
    strncpy(number, string + matches[0].rm_so, matches[0].rm_eo - matches[0].rm_so);
    if (*number == '#') {
      op[opindex]->kind = CONSTATNT;
      op[opindex]->value = atoi(number + 1);
    } else if (*number == 'l') {
      op[opindex]->kind = LABEL;
      op[opindex]->value = atoi(number + 1);
    } else if (*number == 'v') {
      op[opindex]->kind = VARIABLE;
      int tv = atoi(number + 1);
      vmax = (tv > vmax) ? tv : vmax;
      op[opindex]->value = tv;
    } else if (*number == 't') {
      op[opindex]->kind = TTMP;
      int tv = atoi(number + 1);
      tmax = (tv > tmax) ? tv : tmax;
      op[opindex]->value = tv;
    }
    free(number);
    string += matches[0].rm_eo;
    opindex++;
  }
  regfree(&regex);
}

int decsize = 0;

void InsertCode(char *buffer, int kind) {
  InterCode code = (InterCode) malloc(sizeof(struct InterCode_));
  code->dead = 0;
  if (kind == DEC || kind == STARTOLEFT || kind == STARFROMLEFT || kind == ADDRTOLEFT) {
    code->dec = (char *) malloc(strlen(buffer) + 4);
    strcpy(code->dec, buffer);
  }
  Operand *op;
  op = (Operand *) malloc(3 * sizeof(Operand));
  op[0] = (Operand) malloc(sizeof(struct Operand_));
  op[1] = (Operand) malloc(sizeof(struct Operand_));
  op[2] = (Operand) malloc(sizeof(struct Operand_));
  getParam(buffer, op);
  code->kind = kind;
  switch (kind) {
    case LABELCODE:
    case FUNCCODE:
    case GOTO:
    case RETURN:
    case DEC:
    case READ:
    case WRITE:
      code->arg1 = op[0];
      code->arg2 = NULL;
      code->result = NULL;
      //code->arg2 = op[1];//
      //code->result = op[2];//
      break;
    case ASSIGN:
    case ADDRTOLEFT:
    case STARTOLEFT:
    case STARFROMLEFT:
      code->result = op[0];
      code->arg1 = op[1];
      code->arg2 = NULL;
      //code->arg2 = op[2];//
      break;
    case ADD:
    case SUB:
    case MUL:
    case DIV:
      code->result = op[0];
      code->arg1 = op[1];
      code->arg2 = op[2];
      break;
    case IFGOTO:
      code->arg1 = op[0];
      code->arg2 = op[1];
      code->result = op[2];
      while (!(*buffer == '>' || *buffer == '<' || *buffer == '=' || *buffer == '!')) {
        buffer++;
        if (*buffer == '>') {
          if (*(buffer + 1) == '=') strcpy(code->relop, ">=");
          else strcpy(code->relop, ">");
          break;
        }
        if (*buffer == '<') {
          if (*(buffer + 1) == '=') strcpy(code->relop, "<=");
          else strcpy(code->relop, "<");
          break;
        }
        if (*buffer == '!') {
          strcpy(code->relop, "!=");
          break;
        }
        if (*buffer == '=') {
          strcpy(code->relop, "==");
          break;
        }
      }
      break;
    default:
      assert(0);
  }
  Codes[++Codeindex] = code;
}

//GetCode:LABELCODE, FUNCCODE,
//GetCode:GOTO, RETURN, DEC, READ, WRITE
//GetBCode:ASSIGN, ADD, SUB, MUL, DIV,
//GetBCode:ADDRTOLEFT, STARTOLEFT, STARFROMLEFT,IFGOTO
int getKind(char *buffer) {
  while (*buffer != '\0') {
    if (*buffer == '+') return ADD;
    else if (*buffer == '-') return SUB;
    else if (*buffer == '*' && *(buffer - 2) != '=') return MUL;
    else if (*buffer == '/') return DIV;
    else if (*buffer == '&') return ADDRTOLEFT;
    else if (*buffer == '=' && (*(buffer + 2) == '*' || *(buffer + 1) == '*')) return STARTOLEFT;
    buffer++;
  }
  return ASSIGN;
}

void SetCode(char *buffer) {
  buffer[strcspn(buffer, "\r")] = '\0';
  while (*buffer == ' ') buffer++;
  if (strlen(buffer) == 0) return;
  if (!strncmp("LABEL", buffer, 5)) InsertCode(buffer, LABELCODE);
  else if (!strncmp("FUNCTION", buffer, 7)) strcpy(function, buffer);
  else if (!strncmp("*", buffer, 1)) InsertCode(buffer, STARFROMLEFT);
  else if (!strncmp("GOTO", buffer, 4)) InsertCode(buffer, GOTO);
  else if (!strncmp("IF", buffer, 2)) InsertCode(buffer, IFGOTO);
  else if (!strncmp("READ", buffer, 4)) InsertCode(buffer, READ);
  else if (!strncmp("WRITE", buffer, 5)) InsertCode(buffer, WRITE);
  else if (!strncmp("DEC", buffer, 3)) InsertCode(buffer, DEC);
  else if (!strncmp("RETURN", buffer, 6)) InsertCode(buffer, RETURN);
  else InsertCode(buffer, getKind(buffer));
}


void ConstructCFG() {
  for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    InterCode code = Codes[bb->code_e];
    if (code->kind == RETURN || i == bbindex) {
      bb->succ[0] = -1;
      bb->succ[1] = -1;
      continue;
    }
    if (code->kind != GOTO && code->kind != IFGOTO) {
      bb->succ[0] = i + 1;
      bb->succ[1] = -1;
      bbs[i + 1]->prednum++;
    } else if (code->kind == GOTO) {
      assert(code->arg1->kind == LABEL);
      int num = code->arg1->value;
      for (int j = 1; j <= bbindex; j++) {
        int flag = 0;
        for (int k = 0; k < bbs[j]->code_cnt - 1; k++) {
          InterCode label = Codes[bbs[j]->code_s + k];
          if (label->kind == LABELCODE && label->arg1->value == num) {
            flag = 1;
          }
        }
        if (flag == 1) {
          bb->succ[0] = j;
          bb->succ[1] = -1;
          bbs[j]->prednum++;
          break;
        }
      }
    } else if (code->kind == IFGOTO) {
      assert(code->result->kind == LABEL);
      int num = code->result->value;
      for (int j = 1; j <= bbindex; j++) {
        int flag = 0;
        for (int k = 0; k < bbs[j]->code_cnt - 1; k++) {
          InterCode label = Codes[bbs[j]->code_s + k];
          if (label->kind == LABELCODE && label->arg1->value == num) {
            flag = 1;
          }
        }
        if (flag == 1) {
          bb->succ[0] = j;//0是true边,1是false边
          bb->succ[1] = i + 1;
          bbs[j]->prednum++;
          bbs[i + 1]->prednum++;
          break;
        }
      }
    }
  }
  //bbs[bbindex]->succ[0] = -1;
  //bbs[bbindex]->succ[1] = -1;
  for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    int prednum = bb->prednum;
    int cnt = 0;
    //printf("size:%d\n", 4 * prednum);
    if (prednum == 0) bb->pred = (int *) malloc(sizeof(int));
    else bb->pred = (int *) malloc(sizeof(int) * prednum);
    for (int j = 1; j <= bbindex; j++) {
      if (bbs[j]->succ[0] == i || bbs[j]->succ[1] == i) {
        bb->pred[cnt] = j;
        cnt++;
      }
    }
    assert(cnt == prednum);
  }
  varNum = tmax + vmax;

  /*for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    printf("index:%d,prednum:%d,succ[0]:%d,succ[1]:%d\n", bb->id, bb->prednum, bb->succ[0], bb->succ[1]);
    printf("code_s:%d,code_e:%d,cnt:%d\n", bb->code_s, bb->code_e, bb->code_cnt);
    printf("pred:");
    for (int j = 0; j < bb->prednum; j++) printf("%d,", bb->pred[j]);
    printf("\n");
  }*/
}

char *opstr(Operand op) {
  if (op == NULL) return "NULL";
  char *tmp = (char *) malloc(16 * sizeof(char));
  switch (op->kind) {
    case VARIABLE:
      sprintf(tmp, "v%d", op->value);
      return tmp;
    case CONSTATNT:
      sprintf(tmp, "#%d", op->value);
      return tmp;
    case LABEL:
      sprintf(tmp, "label%d", op->value);
      return tmp;
    case TTMP:
      sprintf(tmp, "t%d", op->value);
      return tmp;
    default:
      printf("%d\n", op->kind);
      assert(0);
  }
}

void PrintCode(char *file) {
  FILE *fp = stdout;
  if (file != NULL) {
    fp = fopen(file, "w");
  }
  if (fp == NULL) assert(0);
  fprintf(fp, "%s\n", function);
  for (int i = 1; i <= Codeindex; i++) {
    InterCode code = Codes[i];
    if (code == NULL) {
      fprintf(fp, "\n");
      continue;
    }
    if (code->dead == 1) continue;
    Operand arg1 = code->arg1;
    Operand arg2 = code->arg2;
    Operand result = code->result;
    switch (code->kind) {
      case LABELCODE:
        fprintf(fp, "LABEL label%d : ", arg1->value);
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
        fprintf(fp, "GOTO label%d", arg1->value);
        break;
      case IFGOTO:
        fprintf(fp, "IF %s %s %s GOTO label%d", opstr(arg1), code->relop, opstr(arg2), result->value);
        break;
      case RETURN:
        fprintf(fp, "RETURN %s", opstr(arg1));
        break;
      case DEC:
      case ADDRTOLEFT:
      case STARTOLEFT:
      case STARFROMLEFT:
        fprintf(fp, "%s", code->dec);
        break;
      case READ:
        fprintf(fp, "READ %s", opstr(arg1));
        break;
      case WRITE:
        fprintf(fp, "WRITE %s", opstr(arg1));
        break;
      default:
        assert(0);
    }
    fprintf(fp, "\n");
  }
}

void Reset() {
  for (int i = 1; i <= bbindex; i++) {
    BB bb = bbs[i];
    free(bb->constin);
    free(bb->constout);
    free(bb->livein);
    free(bb->liveout);
    free(bb->pred);
    free(bb);
  }
  int num = 1;
  for (int i = 2; i <= Codeindex; i++) {
    InterCode code = Codes[i];
    if (code->dead == 1) {
      free(code);
      continue;
    }
    Codes[++num] = code;
  }
  Codeindex = num;
  bbindex = 0;
}