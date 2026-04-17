/*#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wal_parser.h"

int main(int argc, char *argv[]) {

    if (argc < 2) {
        printf("Usage: %s <wal_file>\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror("Cannot open WAL file");
        return 1;
    }

    XLogRecord record;
    int count = 0;
    int ret;

    printf("Reading WAL records from file: %s\n\n", argv[1]);

    while (count < 10) {

        memset(&record, 0, sizeof(record));

        ret = parse_wal_record(f, &record);

        if (ret == 0)
            break;

        if (ret == -1) {
            fprintf(stderr, "Error parsing WAL record\n");
            break;
        }

       printf("Record #%d:\n", ++count);
        print_record(&record); 

        if (record.payload) {
            free(record.payload);
            record.payload = NULL;
        }
    }

    fclose(f);

    printf("\nDone. Total records read: %d\n", count);
    return 0;
}


*/





#include "wal_parser.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: %s <wal_file>\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f)
    {
        perror("open failed");
        return 1;
    }

    WalPage page;
    XLogRecord r;

    int count = 0;

    //printf("=== LEVEL 3 WAL DECODER STARTED ===\n");

    if (!read_wal_page(f, &page))
    {
        printf("Failed to read WAL page\n");
        return 1;
    }

    while (1)
    {
        int ret = read_xlog_record(&page, &r);

        // ---------------- page reload ----------------
        if (ret == 0)
        {
            if (!read_wal_page(f, &page))
                break;

            continue;
        }

        // ---------------- resync on corruption ----------------
        if (ret == -1)
        {
            page.offset += 1;  // prevents infinite loop
            continue;
        }

        print_record(&r);

        if (r.payload)
        
            free(r.payload);
        //free_record(XLogRecord *r)
        
        count++;
    }

    printf("\nTotal records: %d\n", count);

    fclose(f);
    return 0;
}  









