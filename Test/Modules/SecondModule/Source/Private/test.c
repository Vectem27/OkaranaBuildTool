#include "test.h"
#include <stdio.h>
#include <stdlib.h>

const char* TestFunction(int x)
{   
    char *str = (char*)malloc(50 * sizeof(char));

    sprintf(str, "Test function number : %d + %s", x, TEST_DEF);

    return str;
}
