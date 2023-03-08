%{
    #include"lex.yy.c"
    extern int error;
   /* void yyerror(char* msg){
         printf("Error type B at Line %d: %s\n", yylineno,msg);
    }*/

    void yyerror(char const *msg){
            if(strcmp(msg,"syntax error") != 0){
                printf("Error type B at Line %d: %s\n", yylineno,msg);
            }
            //printf("Error type B at Line %d: %s\n", yylineno,msg);
        }
    extern Node* root;
    extern struct Node *new_node(char *yytext, char *type);
    extern void node_insert(int num, Node *father, Node *child1, Node *child2, Node *child3, Node *child4);
    extern void node_insert5(Node *father, Node *child1, Node *child2, Node *child3, Node *child4, Node *child5);
    extern void node_insert7(Node *father, Node *child1, Node *child2, Node *child3, Node *child4, Node *child5, Node *child6, Node *child7);
    typedef struct Node Node;
%}

%union {
    struct Node* node;
}
%token <node> INT FLOAT ID SEMI COMMA ASSIGNOP RELOP
%token <node> PLUS MINUS STAR DIV AND OR DOT NOT TYPE
%token <node> LP RP LB RB LC RC STRUCT RETURN IF ELSE WHILE FUHAO
%type <node> Program ExtDefList ExtDef ExtDecList Specifier
%type <node> StructSpecifier OptTag Tag VarDec FunDec VarList ParamDec
%type <node> CompSt StmtList Stmt DefList Def DecList Dec Exp Args

%right ASSIGNOP
%left OR
%left AND
%left RELOP
%left PLUS MINUS
%left STAR DIV
%right NOT
%left DOT
%left LB RB
%left LP RP
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE
%start Program


%%

Program:        ExtDefList                          {$$=new_node(NULL,"Program");node_insert(1,$$,$1,NULL,NULL,NULL);root=$$;}
    ;
ExtDefList:     ExtDef ExtDefList                   {$$=new_node(NULL,"ExtDefList");node_insert(2,$$,$1,$2,NULL,NULL);}
    |                                               {$$=NULL;}
    ;
ExtDef:         Specifier ExtDecList SEMI           {$$=new_node(NULL,"ExtDf");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Specifier SEMI                      {$$=new_node(NULL,"ExtDef");node_insert(2,$$,$1,$2,NULL,NULL);}
    |           Specifier FunDec CompSt             {$$=new_node(NULL,"ExtDef");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Specifier error                     {error=1;yyerror("expected \";\".");}
    ;
ExtDecList:     VarDec                              {$$=new_node(NULL,"ExtDecList");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |           VarDec COMMA ExtDecList             {$$=new_node(NULL,"ExtDecList");node_insert(3,$$,$1,$2,$3,NULL);}
    ;


Specifier:      TYPE                                {$$=new_node(NULL,"Specifier");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |           StructSpecifier                     {$$=new_node(NULL,"Specifier");node_insert(1,$$,$1,NULL,NULL,NULL);}
    ;
StructSpecifier:STRUCT OptTag LC DefList RC         {$$=new_node(NULL,"StructSpecifier");node_insert5($$,$1,$2,$3,$4,$5);}
    |           STRUCT Tag                          {$$=new_node(NULL,"StructSpecifier");node_insert(2,$$,$1,$2,NULL,NULL);}
    ;
OptTag:         ID                                  {$$=new_node(NULL,"OptTag");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |                                               {$$=NULL;}
    ;
Tag:            ID                                  {$$=new_node(NULL,"Tag");node_insert(1,$$,$1,NULL,NULL,NULL);}
    ;


VarDec:         ID                                  {$$=new_node(NULL,"VarDec");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |           VarDec LB INT RB                    {$$=new_node(NULL,"VarDec");node_insert(4,$$,$1,$2,$3,$4);}
    |           VarDec LB error RB                  {error=1;yyerror("Var Dec Error.");}
    ;
FunDec:         ID LP VarList RP                    {$$=new_node(NULL,"FunDec");node_insert(4,$$,$1,$2,$3,$4);}
    |           ID LP RP                            {$$=new_node(NULL,"FunDec");node_insert(3,$$,$1,$2,$3,NULL);}
    |           ID LP error RP                            {error=1;yyerror("Func Dec Error.");}
    ;
VarList:        ParamDec COMMA VarList              {$$=new_node(NULL,"VarList");node_insert(3,$$,$1,$2,$3,NULL);}
    |           ParamDec                            {$$=new_node(NULL,"VarList");node_insert(1,$$,$1,NULL,NULL,NULL);}
    ;
ParamDec:       Specifier VarDec                    {$$=new_node(NULL,"ParamDec");node_insert(2,$$,$1,$2,NULL,NULL);}
    ;


CompSt:         LC DefList StmtList RC              {$$=new_node(NULL,"CompSt");node_insert(4,$$,$1,$2,$3,$4);}
   |            LC error RC                            {error=1;yyerror("Compst Error.");}
    ;
StmtList:       Stmt StmtList                       {$$=new_node(NULL,"StmtList");node_insert(2,$$,$1,$2,NULL,NULL);}
    |                                               {$$=NULL;}
    ;
Stmt:           Exp SEMI                            {$$=new_node(NULL,"Stmt");node_insert(2,$$,$1,$2,NULL,NULL);}
    |           RETURN Exp SEMI                     {$$=new_node(NULL,"Stmt");node_insert(3,$$,$1,$2,$3,NULL);}
    |           CompSt                              {$$=new_node(NULL,"Stmt");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |           IF LP Exp RP Stmt %prec LOWER_THAN_ELSE{$$=new_node(NULL,"Stmt");node_insert5($$,$1,$2,$3,$4,$5);}
    |           IF LP Exp RP Stmt ELSE Stmt         {$$=new_node(NULL,"Stmt");node_insert7($$,$1,$2,$3,$4,$5,$6,$7);}
    |           WHILE LP Exp RP Stmt                {$$=new_node(NULL,"Stmt");node_insert5($$,$1,$2,$3,$4,$5);}
    |           IF LP Exp RP error ELSE Stmt        {error=1;yyerror("Stmt Error.");}
    //|           error SEMI                        {error=1;yyerror("Stmt Error.");}
    ;


DefList:        Def DefList                         {$$=new_node(NULL,"DefList");node_insert(2,$$,$1,$2,NULL,NULL);}
    |                                               {$$=NULL;}
    ;
Def:            Specifier DecList SEMI              {$$=new_node(NULL,"Def");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Specifier error SEMI                {error=1;yyerror("def expected \";\".");}
    ;
DecList:        Dec                                 {$$=new_node(NULL,"DecList");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |           Dec COMMA DecList                   {$$=new_node(NULL,"DecList");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Dec error DecList                   {error=1;yyerror("DecList Error.");}
    |           Dec error                           {error=1;yyerror("DecList Error.");}
    ;
Dec:            VarDec                              {$$=new_node(NULL,"Dec");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |           VarDec ASSIGNOP Exp                 {$$=new_node(NULL,"Dec");node_insert(3,$$,$1,$2,$3,NULL);}
    |           VarDec ASSIGNOP error               {error=1;yyerror("Dec Error.");}
    ;


Exp:            Exp ASSIGNOP Exp                    {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp AND Exp                         {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp OR Exp                          {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp RELOP Exp                       {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp PLUS Exp                        {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp MINUS Exp                       {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp STAR Exp                        {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp DIV Exp                         {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           LP  Exp RP                          {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           MINUS Exp                           {$$=new_node(NULL,"Exp");node_insert(2,$$,$1,$2,NULL,NULL);}
    |           NOT Exp                             {$$=new_node(NULL,"Exp");node_insert(2,$$,$1,$2,NULL,NULL);}
    |           ID LP Args RP                       {$$=new_node(NULL,"Exp");node_insert(4,$$,$1,$2,$3,$4);}
    |           ID LP RP                            {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp LB Exp RB                       {$$=new_node(NULL,"Exp");node_insert(4,$$,$1,$2,$3,$4);}
    |           Exp LB error RB                     {error=1;yyerror("Exp Error.");}
    |           Exp DOT ID                          {$$=new_node(NULL,"Exp");node_insert(3,$$,$1,$2,$3,NULL);}
    |           ID                                  {$$=new_node(NULL,"Exp");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |           INT                                 {$$=new_node(NULL,"Exp");node_insert(1,$$,$1,NULL,NULL,NULL);}
    |           FLOAT                               {$$=new_node(NULL,"Exp");node_insert(1,$$,$1,NULL,NULL,NULL);}
    ;

Args:           Exp COMMA Args                      {$$=new_node(NULL,"Args");node_insert(3,$$,$1,$2,$3,NULL);}
    |           Exp                                 {$$=new_node(NULL,"Args");node_insert(1,$$,$1,NULL,NULL,NULL);}
    ;



%%
