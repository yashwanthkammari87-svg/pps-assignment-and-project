#include <stdio.h>
#include <stdlib.h>

#define MAX 8

struct Item
{
    int id;
    int index;
};

int compare(const void *a, const void *b)
{
    struct Item *x = (struct Item *)a;
    struct Item *y = (struct Item *)b;

    if (x->id != y->id)
        return (x->id > y->id) - (x->id < y->id);

    return x->index - y->index;
}

int main()
{
    int rain[MAX][MAX];
    int id[MAX], valid[MAX] = {0};
    long long total[MAX] = {0};
    struct Item sorted[MAX];

    int n, h, i, j, q, key;
    int pos, found, peak = -1;

    printf("Enter sectors and hours (maximum 8): ");
    scanf("%d %d", &n, &h);

    if (n < 1 || n > 8 || h < 1 || h > 8)
    {
        printf("Invalid matrix size\n");
        return 0;
    }

    for (i = 0; i < n; i++)
    {
        printf("Enter sector ID: ");
        scanf("%d", &id[i]);

        for (j = 0; j < h; j++)
        {
            scanf("%d", &rain[i][j]);

            if (rain[i][j] < -1)
            {
                printf("Invalid rainfall\n");
                return 0;
            }

            if (rain[i][j] != -1)
            {
                total[i] += rain[i][j];
                valid[i] = 1;
            }
        }

        if (valid[i])
        {
            printf("Sector %d total = %lld\n",
                   id[i], total[i]);

            if (peak == -1 || total[i] > total[peak])
                peak = i;
        }
        else
        {
            printf("Sector %d has no valid total\n", id[i]);
        }

        sorted[i].id = id[i];
        sorted[i].index = i;
    }

    if (peak != -1)
        printf("\nPeak sector = %d, Total = %lld\n",
               id[peak], total[peak]);
    else
        printf("\nNo valid rainfall totals\n");

    printf("\nEnter number of search queries: ");
    scanf("%d", &q);

    if (q < 0 || q > 40)
    {
        printf("Invalid query count\n");
        return 0;
    }

    /* Sort a copy for multiple queries */
    if (q > 1)
        qsort(sorted, n, sizeof(struct Item), compare);

    for (int k = 0; k < q; k++)
    {
        printf("Enter sector ID to search: ");
        scanf("%d", &key);

        found = -1;

        if (q <= 1)
        {
            /* Sequential search */
            for (i = 0; i < n; i++)
            {
                if (id[i] == key)
                {
                    found = i;
                    break;
                }
            }
        }
        else
        {
            /* Binary search on sorted copy */
            int low = 0, high = n - 1;

            while (low <= high)
            {
                int mid = low + (high - low) / 2;

                if (sorted[mid].id >= key)
                    high = mid - 1;
                else
                    low = mid + 1;
            }

            if (low < n && sorted[low].id == key)
                found = sorted[low].index;
        }

        if (found == -1)
            printf("Sector not found\n");
        else
            printf("Found at original index %d\n", found);
    }

    return 0;
}