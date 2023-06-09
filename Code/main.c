#include "optimizer.h"

int error = 0;
extern InterCode Codes[MAX_LINE];
extern BB bbs[MAX_LINE];
int change = 1;

int main(int argc, char **argv) {
  Init(argv);
  int cnt = 3;
  while (cnt--) {
    InitBB();
    ConstructCFG();
    ConstantPropogation();
    AvailableExpr();
    LiveVariable();
    DeadCode();
    Reset();
  }
  PrintCode(argv[2]);
  return 0;
}

