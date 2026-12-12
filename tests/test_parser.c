#include <assert.h>
#include <limits.h>
#include <stdio.h>

#include "parser.h"

int
main(void)
{
    long value;
    double number;
    int flag;

    /* integers */
    assert(ParseLongOption("123", 0, &value));
    assert(value == 123);

    assert(ParseLongOption("0", 0, &value));
    assert(value == 0);

    assert(!ParseLongOption("-1", 0, &value));
    assert(!ParseLongOption("abc", 0, &value));
    assert(!ParseLongOption("", 0, &value));
    assert(!ParseLongOption("12abc", 0, &value));
    assert(!ParseLongOption("5 ", 0, &value));
    assert(!ParseLongOption("99999999999999999999", 0, &value));

    assert(!ParseLongOption("0", 1, &value));
    assert(ParseLongOption("1", 1, &value));
    assert(value == 1);

    /* floating point */
    assert(ParseDoubleOption("1.5", 0.0, &number));
    assert(number == 1.5);

    assert(ParseDoubleOption("0", 0.0, &number));
    assert(number == 0.0);

    assert(!ParseDoubleOption("-1.5", 0.0, &number));
    assert(!ParseDoubleOption("abc", 0.0, &number));
    assert(!ParseDoubleOption("", 0.0, &number));
    assert(!ParseDoubleOption("1.5x", 0.0, &number));
    assert(!ParseDoubleOption("inf", 0.0, &number));
    assert(!ParseDoubleOption("nan", 0.0, &number));
    assert(!ParseDoubleOption("1e999", 0.0, &number));

    /* booleans */
    assert(ParseBoolOption("true", &flag));
    assert(flag == 1);
    assert(ParseBoolOption("yes", &flag));
    assert(flag == 1);
    assert(ParseBoolOption("on", &flag));
    assert(flag == 1);
    assert(ParseBoolOption("1", &flag));
    assert(flag == 1);

    assert(ParseBoolOption("false", &flag));
    assert(flag == 0);
    assert(ParseBoolOption("no", &flag));
    assert(flag == 0);
    assert(ParseBoolOption("off", &flag));
    assert(flag == 0);
    assert(ParseBoolOption("0", &flag));
    assert(flag == 0);

    assert(!ParseBoolOption("", &flag));
    assert(!ParseBoolOption("maybe", &flag));
    assert(!ParseBoolOption("2", &flag));
    assert(!ParseBoolOption("true ", &flag));

    printf("parser tests passed\n");

    return 0;
}
