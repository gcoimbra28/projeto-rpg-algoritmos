#include "interface/interface.h"

#include <stdlib.h>
#include <time.h>

int main(void)
{
    srand((unsigned int)time(NULL));
    return interface_executar();
}
