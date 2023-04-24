#include "inter.h"

int error = 0;

int main(int argc, char **argv) {
  if (argc <= 1) {
    yyparse();
    return 1;
  }
  FILE *f = fopen(argv[1], "r");
  if (!f) {
    perror(argv[1]);
    return 1;
  }
  yyrestart(f);
  yyparse();
  //print_tree(Root, 0);
  if (error == 0) {
    SyntaxInit();
    Program(Root);
    //PrintSymbolTable();
    InterCodeInit();
    TProgram(Root);
    if (argc == 2) {
      PrintCode(NULL);
    } else
      PrintCode(argv[2]);
  }
  return 0;
}


