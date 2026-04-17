



#ifndef WAL_PARSER_H
#define WAL_PARSER_H

#include <stdint.h>
#include <stdio.h>

#define XLOG_PAGE_SIZE 8192
#define PAGE_HEADER_SIZE 24
#define XLOG_PAGE_MAGIC 0xD1D1

// WAL alignment (critical fix)
#define MAXALIGN(LEN) (((LEN) + 7) & ~7)

// ---------------- PAGE ----------------
typedef struct {
    uint8_t data[XLOG_PAGE_SIZE];
    int offset;
} WalPage;

// ---------------- RECORD ----------------
typedef struct {
    uint32_t xl_tot_len;
    uint32_t xl_xid;
    uint64_t xl_prev;
    uint8_t  xl_info;
    uint8_t  xl_rmid;

    uint8_t *payload;
} XLogRecord;

// ---------------- API ----------------
int read_wal_page(FILE *f, WalPage *page);
int read_xlog_record(WalPage *page, XLogRecord *r);
void print_record(const XLogRecord *r);



#endif   















