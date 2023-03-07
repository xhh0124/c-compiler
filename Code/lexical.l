%{
#define PRINT(X) printf("lex:line %d | %s | %s\n",yylineno,(X),yytext)
#include<stdio.h>
#include"syntax.tab.h"
%}

%option yylineno
SEMI ";"
COMMA ","
ASSIGNOP "="
RELOP >|<|>=|<=|==|!=
PLUS "+"
MINUS "-"
STAR "*"
DIV "/"
AND "&&"
OR "||"
DOT "."
NOT "!"
TYPE int|float
LP "("
RP ")"
LB "["
RB "]"
LC "{"
RC "}"
STRUCT "struct"
RETURN "return"
IF "if"
ELSE "else"
WHILE "while"
DIGIT [0-9]
LETTER [_a-zA-Z]
ID {LETTER}({LETTER}|{DIGIT})*
INT [1-9]{DIGIT}*|"0"
INT8 0[0-7]+
INT16 0[xX][0-9a-fA-F]+
FLOAT ({DIGIT}+"."{DIGIT}+)|(({DIGIT}*"."{DIGIT}+|{DIGIT}+".")[eE][+-]?{DIGIT}+)
NOTE1 "//"
NOTE2 "/*"
FUHAO [ \n\t\r]+

%%
{SEMI} {PRINT("SEMI");}//return SEMI;}
{COMMA} {PRINT("SOMMA");}//return COMMA;}
{ASSIGNOP} {PRINT("ASSIGNOP");}//return ASSIGNOP;}
{RELOP} {PRINT("RELOP");}//return RELOP;}
{PLUS} {PRINT("PLUS");}//return PLUS;}
{MINUS} {PRINT("MINUS");}//return MINUS;}
{STAR} {PRINT("STAR");}//return STAR;}
{DIV} {PRINT("DIV");}//return DIV;}
{AND} {PRINT("AND");}//return AND;}
{OR} {PRINT("OR");}//return OR;}
{DOT} {PRINT("DOT");}//return DOT;}
{NOT} {PRINT("NOT");}//return NOT;}
{TYPE} {PRINT("TYPE");}//return TYPE;}
{LP} {PRINT("LP");}//return LP;}
{RP} {PRINT("RP");}//return RP;}
{LB} {PRINT("LB");}//return LB;}
{RB} {PRINT("RB");}//return RB;}
{LC} {PRINT("LC");}//return LC;}
{RC} {PRINT("RC");}//return RC;}
{STRUCT} {PRINT("STRUCT");}//return STRUCT;}
{RETURN} {PRINT("RETURN");}//return RETURN;}
{IF} {PRINT("IF");}//return IF;}
{ELSE} {PRINT("ELSE");}//return ELSE;}
{WHILE} {PRINT("WHILE");}//return WHILE;}
{ID} {PRINT("ID");}//return ID;}
{INT} {PRINT("INT");}//return INT;}
{INT8} {PRINT("INT8");}//return INT;}
{INT16} {PRINT("INT16");}// return INT;}
{FLOAT} {PRINT("FLOAT");}//return FLOAT;}
{FUHAO} {}//return FUHAO;}
. {PRINT("ERROR");}
%%


