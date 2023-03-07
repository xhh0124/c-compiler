#include<stdio.h>
#include<assert.h>
//extern FILE* yyin;
extern int yylex();
extern int yyrestart();
int yyparse();
int main(int argc,char** argv){
  FILE* f= fopen(argv[1],"r");
  //yyrestart(f);
  yyparse();
  return 0;
}