#include <stdio.h>
#include <string.h>

#define SIZE 32

int readLabel(char s[SIZE])
{
    int ch;
    char *p;

    if (fgets(s, SIZE, stdin) == NULL)
        return 0;

    p = strchr(s, '\n');

    if (p != NULL)
    {
        *p = '\0';
        return 1;
    }

    /* Check the character after the buffer */
    ch = getchar();

    if (ch == '\n' || ch == EOF)
        return 1;

    /* Input is too long: discard remaining characters */
    while (ch != '\n' && ch != EOF)
        ch = getchar();

    return 0;
}

int main()
{
    char site1[SIZE], site2[SIZE];
    char suffix[SIZE], display[SIZE];

    printf("Enter first site name: ");

    if (!readLabel(site1))
    {
        printf("First site name too long\n");
        return 0;
    }

    printf("Enter second site name: ");

    if (!readLabel(site2))
    {
        printf("Second site name too long\n");
        return 0;
    }

    printf("Enter alert suffix: ");

    if (!readLabel(suffix))
    {
        printf("Suffix too long\n");
        return 0;
    }

    if (strcmp(site1, site2) == 0)
        printf("Both site labels are identical\n");
    else
        printf("Site labels are different\n");

    /* Attach suffix safely */
    if (snprintf(display, SIZE, "%s%s",
                 site1, suffix) >= SIZE)
    {
        printf("Display buffer overflow\n");
        return 0;
    }

    printf("Display label: %s\n", display);

    return 0;
}