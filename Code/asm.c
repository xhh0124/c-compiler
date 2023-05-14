#include "asm.h"

FILE *fp;
extern InterCode Codes[MAX_LINE];
extern int CodeIndex;
Varmap funcvarmap[100];
int mapindex = 0;

void PrintAsm(char *file) {
  fp = stdout;
  if (file != NULL) {
    fp = fopen(file, "w");
  }
  if (fp == NULL) assert(0);

  fprintf(fp, ".data\n"
              "_prompt: .asciiz \"Enter an integer:\"\n"
              "_ret: .asciiz \"\\n\"\n"
              ".globl main\n");
  fprintf(fp, ".text\n"
              "read:\n"
              "  li $v0, 4\n"
              "  la $a0, _prompt\n"
              "  syscall\n"
              "  li $v0, 5\n"
              "  syscall\n"
              "  jr $ra\n\n");
  fprintf(fp, "write:\n"
              "  li $v0, 1\n"
              "  syscall\n"
              "  li $v0, 4\n"
              "  la $a0, _ret\n"
              "  syscall\n"
              "  move $v0, $0\n"
              "  jr $ra\n");
  assert(Codes[1]->kind == FUNCCODE);
  for (int i = 1; i <= CodeIndex; i++) {
    if (Codes[i] == NULL) continue;
    if (Codes[i]->kind == FUNCCODE) {
      Varmap map = (Varmap) malloc(sizeof(struct Varmap_));
      map->funcname = Codes[i]->arg1->u.name;
      map->name = "hheeaadd";
      funcvarmap[mapindex++] = map;
      PrintFUNC(i, map);
    }
  }
  fclose(fp);
}

char *optochar(Operand op) {
  switch (op->kind) {
    case VARIABLE:
      return op->u.name;
    case CONSTATNT:
      assert(0);
      break;
    case LABEL: {
      char *label = (char *) malloc(8);
      sprintf(label, "label%d", op->u.label_no);
      return label;
    }
    case TTMP: {
      char *tmp = (char *) malloc(8);
      sprintf(tmp, "t%d", op->u.var_no);
      return tmp;
    }
    default:
      assert(0);
  }
}

int paramnum = 1;
int argnum = 0;

void PrintFUNC(int funcindex, Varmap map) {
  assert(Codes[funcindex]->kind == FUNCCODE);
  char *funcname = Codes[funcindex]->arg1->u.name;
  int overindex = funcindex + 1;
  while (Codes[overindex] != NULL && Codes[overindex]->kind != FUNCCODE) overindex++;
  fprintf(fp, "\n%s:\n", Codes[funcindex]->arg1->u.name);
  fprintf(fp, "  move $gp, $sp\n");
  int offset = 0;
  Varmap curmap = map;
  for (int i = funcindex + 1; i < overindex; i++) {//获取用到的变量入栈
    InterCode stmt = Codes[i];
    Operand op = NULL;
    switch (stmt->kind) {
      case READ:
      case DEC:
      case PARAM:
        op = stmt->arg1;
        break;
      case CALL:
      case ASSIGN:
      case ADD:
      case SUB:
      case MUL:
      case DIV:
      case ADDRTOLEFT:
      case STARTOLEFT:
        op = stmt->result;
        break;
      default:
        op = NULL;
    }//栈上分配内存
    if (op != NULL) {
      if (stmt->kind != DEC) {
        char *name = optochar(op);
        Varmap tmp = map;
        while (tmp != NULL) {
          if (!strcmp(tmp->name, name)) goto lal;
          tmp = tmp->next;
        }
        fprintf(fp, "  addi $sp, $sp, -4\n");
        Varmap varmap = (Varmap) malloc(sizeof(struct Varmap_));
        varmap->funcname = funcname;
        varmap->name = optochar(op);
        offset += 4;
        varmap->offset = offset;
        varmap->next = NULL;
        curmap->next = varmap;
        curmap = varmap;
        lal:;
      } else {
        fprintf(fp, "  addi $sp, $sp, -%d\n", stmt->u.DecSize);
        fprintf(fp, "  sw $sp -4($sp)\n");
        fprintf(fp, "  addi $sp, $sp, -4\n");
        //结构体的保存:开辟一个内存，然后再开4字节(低地址)存放这大内存的基址(低地址端)
        Varmap varmap = (Varmap) malloc(sizeof(struct Varmap_));
        varmap->funcname = funcname;
        varmap->name = optochar(op);
        offset += 4 + stmt->u.DecSize;
        varmap->offset = offset;
        varmap->next = NULL;
        curmap->next = varmap;
        curmap = varmap;
      }
    }
  }
  paramnum = 0;
  for (int i = funcindex + 1; i < overindex; i++)
    PrintStmt(i, map);
}

int searchoffset(Varmap map, Operand op) {
  char *name = optochar(op);
  while (map != NULL) {
    if (!strcmp(map->name, name)) return map->offset;
    map = map->next;
  }
  //used but not defined
  return 4;
  assert(0);
}

//GetCode:LABELCODE, FUNCCODE,
//GetCode:GOTO, RETURN, DEC, ARG, PARAM, READ, WRITE
//GetBCode:ASSIGN, ADD, SUB, MUL, DIV,
//GetBCode:ADDRTOLEFT, STARTOLEFT, STARFROMLEFT,IFGOTO,CALL


void PrintStmt(int index, Varmap map) {
  InterCode code = Codes[index];
  int kind = code->kind;
  if (kind == LABELCODE) fprintf(fp, "%s:\n", optochar(code->arg1));
  else if (kind == GOTO) fprintf(fp, "  j %s\n", optochar(code->arg1));
  else if (kind == RETURN) {
    Operand arg1 = code->arg1;
    if (arg1->kind == CONSTATNT) fprintf(fp, "  li $t1, %d\n", arg1->u.value);
    else fprintf(fp, "  lw $t1, -%d($gp)\n", searchoffset(map, arg1));
    fprintf(fp, "  move $v0, $t1\n");
    fprintf(fp, "  jr $ra\n");
  } else if (kind == DEC || kind == FUNCCODE) return;
  else if (kind == READ) {
    Operand op = code->arg1;
    fprintf(fp, "  addi $sp, $sp, -4\n"
                "  sw $ra, 0($sp)\n"
                "  jal read\n"
                "  lw $ra, 0($sp)\n"
                "  addi $sp, $sp,  4\n"
                "  move $t1, $v0\n"
                "  sw $t1, -%d($gp)\n", searchoffset(map, op));
  } else if (kind == WRITE) {
    Operand op = code->arg1;
    fprintf(fp, "  addi $sp, $sp, -8\n"
                "  sw $a0, 0($sp)\n"
                "  sw $ra, 4($sp)\n");
    if (op->kind == CONSTATNT) fprintf(fp, "  li $t1, %d\n", op->u.value);
    else fprintf(fp, "  lw $t1, -%d($gp)\n", searchoffset(map, op));
    fprintf(fp, "  move $a0, $t1\n"
                "  jal write\n"
                "  lw $a0, 0($sp)\n"
                "  lw $ra, 4($sp)\n"
                "  addi $sp, $sp, 8\n");
  } else if (kind == ASSIGN) {
    Operand arg1 = code->arg1, result = code->result;
    int offres = searchoffset(map, result);
    if (arg1->kind == TTMP || arg1->kind == VARIABLE) {
      int offarg1 = searchoffset(map, arg1);
      fprintf(fp, "  lw $t1, -%d($gp)\n", offarg1);
    } else fprintf(fp, "  li $t1, %d\n", arg1->u.value);
    fprintf(fp, "  sw $t1, -%d($gp)\n", offres);
  } else if (kind == ADD) {
    Operand arg1 = code->arg1, arg2 = code->arg2, result = code->result;
    int offres = searchoffset(map, result);
    if (arg1->kind == CONSTATNT && arg2->kind == CONSTATNT) {
      fprintf(fp, "  li $t1, %d\n", arg1->u.value + arg2->u.value);
    } else if (arg1->kind == CONSTATNT) {
      int offarg2 = searchoffset(map, arg2);
      fprintf(fp, "  lw $t1, -%d($gp)\n", offarg2);
      fprintf(fp, "  addi $t1, $t1, %d\n", arg1->u.value);
    } else if (arg2->kind == CONSTATNT) {
      int offarg1 = searchoffset(map, arg1);
      fprintf(fp, "  lw $t1, -%d($gp)\n", offarg1);
      fprintf(fp, "  addi $t1, $t1, %d\n", arg2->u.value);
    } else {
      int offarg1 = searchoffset(map, arg1);
      int offarg2 = searchoffset(map, arg2);
      fprintf(fp, "  lw $t2, -%d($gp)\n", offarg1);
      fprintf(fp, "  lw $t3, -%d($gp)\n", offarg2);
      fprintf(fp, "  add $t1, $t2, $t3\n");
    }
    fprintf(fp, "  sw $t1, -%d($gp)\n", offres);
  } else if (kind == SUB) {
    Operand arg1 = code->arg1, arg2 = code->arg2, result = code->result;
    int offres = searchoffset(map, result);
    if (arg1->kind == CONSTATNT && arg2->kind == CONSTATNT) {
      fprintf(fp, "  li $t1, %d\n", arg1->u.value - arg2->u.value);
    } else if (arg1->kind == CONSTATNT) {
      int offarg2 = searchoffset(map, arg2);
      fprintf(fp, "  lw $t1, -%d($gp)\n", offarg2);
      fprintf(fp, "  li $t2, 0\n");
      fprintf(fp, "  sub $t1, $t2, $t1\n");
      fprintf(fp, "  addi $t1, $t1, %d\n", arg1->u.value);
    } else if (arg2->kind == CONSTATNT) {
      int offarg1 = searchoffset(map, arg1);
      fprintf(fp, "  lw $t1, -%d($gp)\n", offarg1);
      fprintf(fp, "  addi $t1, $t1, -%d\n", arg2->u.value);
    } else {
      int offarg1 = searchoffset(map, arg1);
      int offarg2 = searchoffset(map, arg2);
      fprintf(fp, "  lw $t2, -%d($gp)\n", offarg1);
      fprintf(fp, "  lw $t3, -%d($gp)\n", offarg2);
      fprintf(fp, "  sub $t1, $t2, $t3\n");
    }
    fprintf(fp, "  sw $t1, -%d($gp)\n", offres);
  } else if (kind == MUL || kind == DIV) {
    Operand arg1 = code->arg1, arg2 = code->arg2, result = code->result;
    int offres = searchoffset(map, result);
    if (arg1->kind == CONSTATNT) fprintf(fp, "  li $t2, %d\n", arg1->u.value);
    else fprintf(fp, "  lw $t2, -%d($gp)\n", searchoffset(map, arg1));
    if (arg2->kind == CONSTATNT) fprintf(fp, "  li $t3, %d\n", arg2->u.value);
    else fprintf(fp, "  lw $t3, -%d($gp)\n", searchoffset(map, arg2));
    if (kind == MUL) fprintf(fp, "  mul $t1, $t2, $t3\n");
    if (kind == DIV) {
      fprintf(fp, "  div $t2, $t3\n");
      fprintf(fp, "  mflo $t1\n");
    }
    fprintf(fp, "  sw $t1, -%d($gp)\n", offres);
  } else if (kind == ADDRTOLEFT) {
    // 肯定是 t1=&a
    Operand arg1 = code->arg1, result = code->result;
    assert(arg1->kind == VARIABLE && result->kind == TTMP);
    int offres = searchoffset(map, result);
    int offarg1 = searchoffset(map, arg1);
    fprintf(fp, "  lw $t1, -%d($gp)\n", offarg1);
    fprintf(fp, "  sw $t1, -%d($gp)\n", offres);
  } else if (kind == STARTOLEFT) {
    // t1=*t2
    Operand arg1 = code->arg1, result = code->result;
    int offres = searchoffset(map, result);
    int offarg1 = searchoffset(map, arg1);
    fprintf(fp, "  lw $t2, -%d($gp)\n", offarg1);
    fprintf(fp, "  lw $t1, 0($t2)\n");
    fprintf(fp, "  sw $t1, -%d($gp)\n", offres);
  } else if (kind == STARFROMLEFT) {
    //*t1=t2
    Operand arg1 = code->arg1, result = code->result;
    int offres = searchoffset(map, result);
    if (arg1->kind == CONSTATNT) fprintf(fp, "  li $t1, %d\n", arg1->u.value);
    else fprintf(fp, "  lw $t1, -%d($gp)\n", searchoffset(map, arg1));
    fprintf(fp, "  lw $t2, -%d($gp)\n", offres);
    fprintf(fp, "  sw $t1, 0($t2)\n");
  } else if (kind == IFGOTO) {
    char *relop = code->u.relop;
    Operand arg1 = code->arg1, arg2 = code->arg2;
    char *label = optochar(code->result);
    if (arg1->kind == CONSTATNT) fprintf(fp, "  li $t1, %d\n", arg1->u.value);
    else fprintf(fp, "  lw $t1, -%d($gp)\n", searchoffset(map, arg1));
    if (arg2->kind == CONSTATNT) fprintf(fp, "  li $t2, %d\n", arg2->u.value);
    else fprintf(fp, "  lw $t2, -%d($gp)\n", searchoffset(map, arg2));
    if (!strcmp(relop, "==")) fprintf(fp, "  beq $t1, $t2, %s\n", label);
    else if (!strcmp(relop, "!=")) fprintf(fp, "  bne $t1, $t2, %s\n", label);
    else if (!strcmp(relop, ">")) fprintf(fp, "  bgt $t1, $t2, %s\n", label);
    else if (!strcmp(relop, "<")) fprintf(fp, "  blt $t1, $t2, %s\n", label);
    else if (!strcmp(relop, ">=")) fprintf(fp, "  bge $t1, $t2, %s\n", label);
    else if (!strcmp(relop, "<=")) fprintf(fp, "  ble $t1, $t2, %s\n", label);
  } else if (kind == CALL) {
    Operand op = code->arg1;
    fprintf(fp, "  addi $sp, $sp, -20\n"
                "  sw $t1, 0($sp)\n"
                "  sw $t2, 4($sp)\n"
                "  sw $t3, 8($sp)\n"
                "  sw $gp, 12($sp)\n"
                "  sw $ra, 16($sp)\n"
                "  jal %s\n", op->u.name);
    fprintf(fp, "  move $sp, $gp\n"
                "  lw $t1, 0($sp)\n"
                "  lw $t2, 4($sp)\n"
                "  lw $t3, 8($sp)\n"
                "  lw $gp, 12($sp)\n"
                "  lw $ra, 16($sp)\n"
                "  addi $sp, $sp, 20\n"
                "  addi $sp, $sp, %d\n", 4 * argnum);
    fprintf(fp, "  move $t1, $v0\n"
                "  sw $t1, -%d($gp)\n", searchoffset(map, code->result));
    argnum = 0;
  } else if (kind == PARAM) {
    Operand op = code->arg1;
    int offset = 20 + paramnum * 4;
    fprintf(fp, "  lw $t1, %d($gp)\n", offset);
    fprintf(fp, "  sw $t1, -%d($gp)\n", searchoffset(map, op));
    paramnum++;
  } else if (kind == ARG) {
    Operand op = code->arg1;
    if (op->kind != CONSTATNT) {
      fprintf(fp, "  addi $sp, $sp, -4\n"
                  "  lw $t1, -%d($gp)\n"
                  "  sw $t1, 0($sp)\n", searchoffset(map, op));
    } else
      fprintf(fp, "  addi $sp, $sp, -4\n"
                  "  li $t1, %d\n"
                  "  sw $t1, 0($sp)\n", op->u.value);
    argnum++;
  } else
    assert(0);
}