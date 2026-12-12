#ifndef STRAYNEKO_PARSER_H
#define STRAYNEKO_PARSER_H

int ParseLongOption(
    const char *value,
    long minimum,
    long *result
);

int ParseDoubleOption(
    const char *value,
    double minimum,
    double *result
);

/* Accepts true/false, yes/no, on/off and 1/0 (lowercase). */
int ParseBoolOption(
    const char *value,
    int *result
);

#endif /* STRAYNEKO_PARSER_H */
