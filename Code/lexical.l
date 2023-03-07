%{
//#define DEBUG
#ifdef DEBUG
#define PRINT(X) printf("lex:line %d | %s | %s\n",yylineno,(X),yytext)
#else
#define PRINT(X)
#endif

#include<stdio.h>
#include"syntax.tab.h"
typedef struct Node Node;
extern Node* new_node(char* yytext,char* type);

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
{SEMI}          {PRINT("SEMI");yylval.node=new_node(yytext,"SEMI"); return SEMI;}
{COMMA}         {PRINT("COMMA");yylval.node=new_node(yytext,"COMMA");return COMMA;}
{ASSIGNOP}      {PRINT("ASSIGNOP");yylval.node=new_node(yytext,"ASSIGNOP");return ASSIGNOP;}
{RELOP}         {PRINT("RELOP");yylval.node=new_node(yytext,"RELOP");return RELOP;}
{PLUS}          {PRINT("PLUS");yylval.node=new_node(yytext,"PLUS");return PLUS;}
{MINUS}         {PRINT("MINUS");yylval.node=new_node(yytext,"MINUS");return MINUS;}
{STAR}          {PRINT("STAR");yylval.node=new_node(yytext,"STAR");return STAR;}
{DIV}           {PRINT("DIV");yylval.node=new_node(yytext,"DIV");return DIV;}
{AND}           {PRINT("AND");yylval.node=new_node(yytext,"AND");return AND;}
{OR}            {PRINT("OR");yylval.node=new_node(yytext,"OR");return OR;}
{DOT}           {PRINT("DOT");yylval.node=new_node(yytext,"DOT");return DOT;}
{NOT}           {PRINT("NOT");yylval.node=new_node(yytext,"NOT");return NOT;}
{TYPE}          {PRINT("TYPE");yylval.node=new_node(yytext,"TYPE");return TYPE;}
{LP}            {PRINT("LP");yylval.node=new_node(yytext,"LP");return LP;}
{RP}            {PRINT("RP");yylval.node=new_node(yytext,"RP");return RP;}
{LB}            {PRINT("LB");yylval.node=new_node(yytext,"LB");return LB;}
{RB}            {PRINT("RB");yylval.node=new_node(yytext,"RB");return RB;}
{LC}            {PRINT("LC");yylval.node=new_node(yytext,"LC");return LC;}
{RC}            {PRINT("RC");yylval.node=new_node(yytext,"RC");return RC;}
{STRUCT}        {PRINT("STRUCT");yylval.node=new_node(yytext,"STRUCT");return STRUCT;}
{RETURN}        {PRINT("RETURN");yylval.node=new_node(yytext,"RETURN");return RETURN;}
{IF}            {PRINT("IF");yylval.node=new_node(yytext,"IF");return IF;}
{ELSE}          {PRINT("ELSE");yylval.node=new_node(yytext,"ELSE");return ELSE;}
{WHILE}         {PRINT("WHILE");yylval.node=new_node(yytext,"WHILE");return WHILE;}
{ID}            {PRINT("ID");yylval.node=new_node(yytext,"ID");return ID;}
{INT}           {PRINT("INT");yylval.node=new_node(yytext,"INT");return INT;}
{INT8}          {PRINT("INT8");yylval.node=new_node(yytext,"INT8");return INT;}
{INT16}         {PRINT("INT16");yylval.node=new_node(yytext,"INT16");return INT;}
{FLOAT}         {PRINT("FLOAT");yylval.node=new_node(yytext,"FLOAT");return FLOAT;}
{FUHAO} {}
.               {PRINT("ERROR");}
%%


