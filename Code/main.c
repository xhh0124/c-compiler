#include "optimizer.h"

int error = 0;
extern InterCode Codes[MAX_LINE];
extern BB bbs[MAX_LINE];

int main(int argc, char **argv) {
  Init(argv);
  //for (int i = 1; i <= 20; i++) {
  InitBB();
  ConstructCFG();
  //AvailableExpr();
  ConstantPropogation();
  LiveVariable();
  DeadCode();
  Reset();
  //}
  PrintCode(argv[2]);
  return 0;
}

