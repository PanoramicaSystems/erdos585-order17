// Additional truth-table test, optional due to 256 MiB table and runtime.
#define main controls_main
#include "controls.cpp"
#undef main
int main(){exhaustive(8);}
