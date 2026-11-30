#include "lab_io.h"
int main(void){io_init();lab_init();for(;;){lab_step();io_delay(1);}}
