#include <stdio.h>

#define MAX 40

/* Validate readings */
int validate(int depth[], int rise[], int n)
{
    int i;

    if (depth == NULL || rise == NULL || n < 1 || n > MAX)
        return 0;

    for (i = 0; i < n; i++)
    {
        if (depth[i] < -1 || rise[i] < -1)
            return 0;
    }

    return 1;
}

/* Find peak hour */
int findPeak(int depth[], int n)
{
    int i, peak = -1;

    for (i = 0; i < n; i++)
    {
        if (depth[i] != -1 &&
            (peak == -1 || depth[i] > depth[peak]))
            peak = i;
    }

    return peak;
}

/* Calculate alert */
int calculateAlert(int depth[], int rise[], int n)
{
    int i, alert = 0;

    for (i = 0; i < n; i++)
    {
        if ((depth[i] != -1 && depth[i] >= 5) ||
            (rise[i] != -1 && rise[i] >= 2))
            return 2;
    }

    for (i = 0; i < n; i++)
    {
        if ((depth[i] != -1 && depth[i] >= 3) ||
            (rise[i] != -1 && rise[i] >= 1))
            alert = 1;
    }

    return alert;
}

/* Process one sector */
int processSector(int depth[], int rise[], int n,
                  int *peakHour, int *alertLevel)
{
    int p, a;

    /* Reject invalid or identical output pointers */
    if (peakHour == NULL || alertLevel == NULL ||
        peakHour == alertLevel)
        return 0;

    if (!validate(depth, rise, n))
        return 0;

    p = findPeak(depth, n);

    if (p == -1)
        return 0;

    a = calculateAlert(depth, rise, n);

    /* Commit both outputs after successful processing */
    *peakHour = p;
    *alertLevel = a;

    return 1;
}

int main()
{
    int depth[MAX][MAX], rise[MAX][MAX];
    int peakHour[MAX], alertLevel[MAX];
    int n, h, i, j;

    printf("Enter number of sectors and hours: ");
    scanf("%d %d", &n, &h);

    if (n < 1 || n > MAX || h < 1 || h > MAX)
    {
        printf("Invalid input\n");
        return 0;
    }

    for (i = 0; i < n; i++)
    {
        printf("\nEnter depth and rise for sector %d:\n", i + 1);

        for (j = 0; j < h; j++)
            scanf("%d %d", &depth[i][j], &rise[i][j]);

        peakHour[i] = -1;
        alertLevel[i] = -1;

        if (!processSector(depth[i], rise[i], h,
                           &peakHour[i], &alertLevel[i]))
        {
            printf("Sector %d: Processing failed\n", i + 1);
            continue;
        }

        printf("Sector %d Peak Hour = %d\n",
               i + 1, peakHour[i]);

        printf("Sector %d Alert Level = %d\n",
               i + 1, alertLevel[i]);
    }

    return 0;
}