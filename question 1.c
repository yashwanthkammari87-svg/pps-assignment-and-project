#include <stdio.h>
#include <math.h>

int main()
{
    long double a, b, c, H, D;
    long double r1, r2, q, earliest = 0;
    int found = 0;

    printf("Enter a, b, c and H: ");
    if (scanf("%Lf %Lf %Lf %Lf", &a, &b, &c, &H) != 4)
    {
        printf("Invalid input\n");
        return 0;
    }

    /* Priority: threshold already reached */
    if (c >= H)
    {
        printf("Earliest warning time = 0 hours\n");
        return 0;
    }

    /* Linear equation */
    if (a == 0)
    {
        if (b == 0)
            printf("No threshold crossing\n");
        else
        {
            r1 = (H - c) / b;

            if (r1 >= 0 && r1 <= 24)
                printf("Earliest warning time = %.6Lf hours\n", r1);
            else
                printf("No crossing within 24 hours\n");
        }

        return 0;
    }

    D = fmal(b, b, -4.0L * a * (c - H));

    if (D < 0)
    {
        printf("No real roots\n");
        return 0;
    }

    if (D == 0)
    {
        r1 = -b / (2 * a);

        if (r1 >= 0 && r1 <= 24)
            printf("Repeated root = %.6Lf hours\n", r1);
        else
            printf("No crossing within 24 hours\n");

        return 0;
    }

    /* Stable quadratic formula */
    q = -0.5L * (b + copysignl(sqrtl(D), b));

    if (q == 0)
    {
        r1 = (-b - sqrtl(D)) / (2 * a);
        r2 = (-b + sqrtl(D)) / (2 * a);
    }
    else
    {
        r1 = q / a;
        r2 = (c - H) / q;
    }

    /* Select earliest valid root */
    if (r1 >= 0 && r1 <= 24)
    {
        earliest = r1;
        found = 1;
    }

    if (r2 >= 0 && r2 <= 24)
    {
        if (!found || r2 < earliest)
        {
            earliest = r2;
            found = 1;
        }
    }

    if (found)
        printf("Earliest warning time = %.6Lf hours\n", earliest);
    else
        printf("No crossing within 24 hours\n");

    return 0;
}