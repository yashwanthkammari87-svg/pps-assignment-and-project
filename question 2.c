#include <stdio.h>

#define MAX 40

int main()
{
    int alert[MAX] = {0};
    int n, m, i;
    int sector, depth, rise;
    int candidate;

    printf("Enter number of sectors: ");
    scanf("%d", &n);

    if (n < 1 || n > MAX)
    {
        printf("Invalid number of sectors\n");
        return 0;
    }

    printf("Enter number of sensor records: ");
    scanf("%d", &m);

    if (m < 0 || m > MAX)
    {
        printf("Invalid number of records\n");
        return 0;
    }

    for (i = 0; i < m; i++)
    {
        printf("Enter sector, depth and rise: ");
        scanf("%d %d %d", &sector, &depth, &rise);

        if (sector < 0 || sector >= n ||
            depth < -1 || rise < -1)
        {
            printf("Invalid record ignored\n");
            continue;
        }

        candidate = 0;

        /* Critical has highest priority */
        if ((depth != -1 && depth >= 5) ||
            (rise != -1 && rise >= 2))
        {
            candidate = 2;
        }

        /* Amber classification */
        else if ((depth != -1 && depth >= 3) ||
                 (rise != -1 && rise >= 1))
        {
            candidate = 1;
        }

        /* Update only if alert increases */
        if (candidate > alert[sector])
            alert[sector] = candidate;
    }

    printf("\nFinal sector alerts:\n");

    for (i = 0; i < n; i++)
    {
        printf("Sector %d: ", i);

        if (alert[i] == 2)
            printf("CRITICAL\n");
        else if (alert[i] == 1)
            printf("AMBER\n");
        else
            printf("NORMAL\n");
    }

    return 0;
}