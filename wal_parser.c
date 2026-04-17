/*#include "wal_parser.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

// ---------------- RMGR NAME ----------------

static const char* get_rmgr_name(uint8_t rmid) {
    switch (rmid) {
        case 0: return "HEAP";
        case 1: return "BTREE";
        case 2: return "HASH";
        case 3: return "GIN";
        case 4: return "GIST";
        case 5: return "SEQ";
        case 6: return "SPGIST";
        case 7: return "BRIN";
        case 8: return "XACT";
        default: return "UNKNOWN";
    }
}

// ---------------- OPERATION ----------------

static const char* get_heap_operation(uint8_t info) {
    uint8_t op = info & 0xF0;

    switch (op) {
        case 0x00: return "INSERT";
        case 0x10: return "DELETE";
        case 0x20: return "UPDATE";
        case 0x40: return "HOT UPDATE";
        default:   return "UNKNOWN";
    }
}

// ---------------- SAFE READ HELPERS ----------------

static uint32_t read_u32(const uint8_t *buf) {
    uint32_t v;
    memcpy(&v, buf, sizeof(v));
    return v;
}

static uint64_t read_u64(const uint8_t *buf) {
    uint64_t v;
    memcpy(&v, buf, sizeof(v));
    return v;
}

static uint16_t read_u16(const uint8_t *buf) {
    uint16_t v;
    memcpy(&v, buf, sizeof(v));
    return v;
}

// ---------------- PARSER ----------------

int parse_wal_record(FILE *f, XLogRecord *record) {
    uint8_t header[24];

    record->payload = NULL;

    size_t n = fread(header, 1, 24, f);
    if (n == 0)
        return 0; // EOF
    if (n != 24)
        return -1; // corrupted

    record->xl_tot_len = read_u32(header + 0);
    record->xl_xid     = read_u32(header + 4);
    record->xl_prev    = read_u64(header + 8);
    record->xl_info    = header[16];
    record->xl_rmid    = header[17];
    record->padding    = read_u16(header + 18);
    record->crc        = read_u32(header + 20);

    if (record->xl_tot_len < 24)
        return -1;

    uint32_t payload_size = record->xl_tot_len - 24;

    record->payload = (uint8_t*)malloc(payload_size);
    if (!record->payload)
        return -1;

    if (fread(record->payload, 1, payload_size, f) != payload_size) {
        free(record->payload);
        record->payload = NULL;
        return -1;
    }

    return 1;
}

// ---------------- HEX DUMP ----------------

static void hex_dump(const uint8_t *data, uint32_t len) {
    for (uint32_t i = 0; i < len; i += 16) {
        printf("%08X  ", i);

        for (int j = 0; j < 16; j++) {
            if (i + j < len)
                printf("%02X ", data[i + j]);
            else
                printf("   ");
        }

        printf(" ");

        for (int j = 0; j < 16 && i + j < len; j++) {
            unsigned char c = data[i + j];
            printf("%c", isprint(c) ? c : '.');
        }

        printf("\n");
    }
}

// ---------------- PRINT ----------------

void print_wal_record(const XLogRecord *record) {
    uint32_t payload_size = record->xl_tot_len - 24;

    printf("\n================ WAL RECORD ================\n");
    printf("Total Length : %u\n", record->xl_tot_len);
    printf("Transaction  : %u\n", record->xl_xid);
    printf("Prev LSN     : %lu\n", record->xl_prev);
    printf("RMGR         : %s (%u)\n", get_rmgr_name(record->xl_rmid), record->xl_rmid);
    printf("Info Flags   : 0x%X\n", record->xl_info);

    if (record->xl_rmid == 0) {
        printf("Operation    : HEAP %s\n", get_heap_operation(record->xl_info));
    }
//printf("\n--- RAW PAYLOAD (HEX DUMP) ---\n");
//hex_dump(record->payload, payload_size);
    //uint8_t *ptr = record->payload;
    //uint8_t *end = record->payload + payload_size;

    /*printf("\n--- Block Headers ---\n");

    while (ptr + 4 <= end) {
        uint8_t block_id = ptr[0];

        if (block_id == 0xFF) {
            ptr++;
            break;
        }

        if (ptr + 4 > end) break;

        uint8_t id = ptr[0];
        uint8_t flags = ptr[1];
        uint16_t len = 0;
        memcpy(&len, ptr + 2, sizeof(uint16_t));

        printf("📦 Block %u\n", id);
        printf("   Fork Flags : %u\n", flags);
        printf("   Data Length: %u\n", len);

        ptr += 4;

        if (ptr + len > end) {
            printf("⚠️ Corrupted block data\n");
            return;
        }

        ptr += len;
    }

    if (ptr + 4 <= end) {
        uint32_t len = 0;
        memcpy(&len, ptr, sizeof(uint32_t));
        ptr += 4;

        printf("\n--- Main Data ---\n");
        printf("Length: %u bytes\n", len);

        if (ptr + len <= end) {
            hex_dump(ptr, len);
        } else {
            printf("⚠️ Corrupted main data\n");
        }
    }

    printf("\nCRC: %08X\n", record->crc);
    printf("===========================================\n");  */
//}







/*


#include "wal_parser.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

// ---------------- RMGR ----------------

static const char* get_rmgr(uint8_t rmid)
{
    switch (rmid) {
        case 0: return "HEAP";
        case 1: return "BTREE";
        case 2: return "HASH";
        case 3: return "GIN";
        case 4: return "GIST";
        case 5: return "SEQ";
        case 6: return "SPGIST";
        case 7: return "BRIN";
        case 8: return "XACT";
        default: return "UNKNOWN";
    }
}

// ---------------- HEAP OPS ----------------

static const char* get_op(uint8_t info)
{
    switch (info & 0xF0) {
        case 0x00: return "INSERT";
        case 0x10: return "DELETE";
        case 0x20: return "UPDATE";
        case 0x40: return "HOT UPDATE";
        default:   return "UNKNOWN";
    }
}

// ---------------- SAFE READ ----------------

static uint32_t rd32(const uint8_t *b)
{
    uint32_t v;
    memcpy(&v, b, 4);
    return v;
}

static uint64_t rd64(const uint8_t *b)
{
    uint64_t v;
    memcpy(&v, b, 8);
    return v;
}

// ---------------- VALIDATION ----------------

static int valid_len(uint32_t len)
{
    return (len >= 24 && len < 1000000);
}

// ---------------- PARSER ----------------

int parse_wal_record(FILE *f, XLogRecord *r)
{
    uint8_t h[24];

    size_t n = fread(h, 1, 24, f);
    if (n != 24)
        return 0;

    r->xl_tot_len = rd32(h + 0);
    r->xl_xid     = rd32(h + 4);
    r->xl_prev    = rd64(h + 8);
    r->xl_info    = h[16];
    r->xl_rmid    = h[17];

    if (!valid_len(r->xl_tot_len)) {
        return -1;
    }

    uint32_t payload_size = r->xl_tot_len - 24;

    r->payload = malloc(payload_size);
    if (!r->payload)
        return -1;

    if (fread(r->payload, 1, payload_size, f) != payload_size) {
        free(r->payload);
        return -1;
    }

    return 1;
}

// ---------------- PRINT ----------------

void print_wal_record(const XLogRecord *r)
{
    printf("\n================ WAL RECORD ================\n");
    printf("Total Length : %u\n", r->xl_tot_len);
    printf("Transaction  : %u\n", r->xl_xid);
    printf("Prev LSN     : %lu\n", r->xl_prev);
    printf("RMGR         : %s (%u)\n", get_rmgr(r->xl_rmid), r->xl_rmid);
    printf("Operation    : %s\n", get_op(r->xl_info));
}
*/




/*#include "wal_parser.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ---------------- helpers ----------------
static uint32_t rd32(const uint8_t *b)
{
    uint32_t v;
    memcpy(&v, b, 4);
    return v;
}

static uint64_t rd64(const uint8_t *b)
{
    uint64_t v;
    memcpy(&v, b, 8);
    return v;
}

static int valid_len(uint32_t len)
{
    return (len >= 24 && len <= XLOG_PAGE_SIZE);
}

// ---------------- RMGR ----------------
static const char* rmgr_name(uint8_t r)
{
    switch (r)
    {
        case 0: return "HEAP";
        case 1: return "BTREE";
        case 2: return "HASH";
        case 3: return "GIN";
        case 4: return "GIST";
        case 5: return "SEQ";
        case 8: return "XACT";
        default: return "UNKNOWN";
    }
}
static inline void print_lsn(uint64_t lsn)
{
    printf("%X/%X",
        (uint32_t)(lsn >> 32),
        (uint32_t)(lsn & 0xFFFFFFFF));
}
// ---------------- PAGE READER ----------------
int read_wal_page(FILE *f, WalPage *page)
{
    size_t n = fread(page->data, 1, XLOG_PAGE_SIZE, f);

    if (n != XLOG_PAGE_SIZE)
        return 0;

    // reset correctly to first record position
    page->offset = PAGE_HEADER_SIZE;

    return 1;
}

// ---------------- RECORD READER ----------------
int read_xlog_record(WalPage *page, XLogRecord *r)
{
    memset(r, 0, sizeof(*r));

    // ---------------- boundary check ----------------
    if (page->offset + 24 > XLOG_PAGE_SIZE)
        return 0;

    uint8_t *p = page->data + page->offset;

    // ---------------- parse header ----------------
    r->xl_tot_len = rd32(p);
    r->xl_xid     = rd32(p + 4);
    r->xl_prev    = rd64(p + 8);
    r->xl_info    = p[16];
    r->xl_rmid    = p[17];

    // ---------------- validate ----------------
    if (!valid_len(r->xl_tot_len))
        return -1;

    uint32_t aligned_len = MAXALIGN(r->xl_tot_len);

    // ---------------- page boundary check ----------------
    if (page->offset + aligned_len > XLOG_PAGE_SIZE)
        return 0;

    uint32_t payload_size = r->xl_tot_len - 24;

    r->payload = (uint8_t *)malloc(payload_size);
    if (!r->payload)
        return -1;

    memcpy(r->payload,
           p + 24,
           payload_size);

    // ---------------- ADVANCE OFFSET (CRITICAL FIX) ----------------
    page->offset += aligned_len;

    return 1;
}

// ---------------- PRINT ----------------
void print_record(const XLogRecord *r)
{
    printf("\n================ WAL RECORD ================\n");
    printf("Length      : %u\n", r->xl_tot_len);
    printf("Transaction : %u\n", r->xl_xid);
   // printf("Prev LSN    : %lu\n", r->xl_prev);
   printf("Prev LSN    : ");
print_lsn(r->xl_prev);
printf("\n");
    printf("RMGR        : %s (%u)\n", rmgr_name(r->xl_rmid), r->xl_rmid);
    printf("INFO        : 0x%x\n", r->xl_info);

    if (r->payload && r->xl_rmid == 0)
    {
        printf("   [HEAP RECORD]\n");

        int len = (r->xl_tot_len - 24 < 32)
                    ? (r->xl_tot_len - 24)
                    : 32;

        printf("   Payload (hex): ");
        for (int i = 0; i < len; i++)
            printf("%02X ", r->payload[i]);

        printf("\n   Payload (ascii): ");
        for (int i = 0; i < len; i++)
        {
            char c = r->payload[i];
            printf("%c", (c >= 32 && c <= 126) ? c : '.');
        }
        printf("\n");
    }
}*/






















/*



#include "wal_parser.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ---------------- helpers ----------------
static uint32_t rd32(const uint8_t *b)
{
    uint32_t v;
    memcpy(&v, b, 4);
    return v;
}

static uint64_t rd64(const uint8_t *b)
{
    uint64_t v;
    memcpy(&v, b, 8);
    return v;
}

static int valid_len(uint32_t len)
{
    return (len >= 24 && len <= XLOG_PAGE_SIZE);
}

// ---------------- RMGR ----------------
static const char* rmgr_name(uint8_t r)
{
    switch (r)
    {
        case 0: return "HEAP";
        case 1: return "BTREE";
        case 2: return "HASH";
        case 3: return "GIN";
        case 4: return "GIST";
        case 5: return "SEQ";
        case 8: return "XACT";
        default: return "UNKNOWN";
    }
}

// ---------------- WAL HEADER STRUCT (FIX) ----------------
typedef struct
{
    uint32_t xl_tot_len;
    uint32_t xl_xid;
    uint64_t xl_prev;
    uint8_t  xl_info;
    uint8_t  xl_rmid;
} XLogRecordHeader;

// ---------------- PAGE READER ----------------
int read_wal_page(FILE *f, WalPage *page)
{
    size_t n = fread(page->data, 1, XLOG_PAGE_SIZE, f);

    if (n != XLOG_PAGE_SIZE)
        return 0;

    page->offset = PAGE_HEADER_SIZE;
    return 1;
}

// ---------------- RECORD READER ----------------
int read_xlog_record(WalPage *page, XLogRecord *r)
{
    memset(r, 0, sizeof(*r));

    //if (page->offset + 24 > XLOG_PAGE_SIZE)
     if (page->offset + sizeof(XLogRecordHeader) > XLOG_PAGE_SIZE)
        //return 0;
        return 0;

    uint8_t *p = page->data + page->offset;

    // ---------------- FIXED PARSING ----------------
    XLogRecordHeader h;
    memcpy(&h, p, sizeof(XLogRecordHeader));

    r->xl_tot_len = h.xl_tot_len;
    r->xl_xid     = h.xl_xid;
    r->xl_prev    = h.xl_prev;
    r->xl_info    = h.xl_info;
    r->xl_rmid    = h.xl_rmid;

    // ---------------- validate ----------------
    if (!valid_len(r->xl_tot_len))
        return -1;

    uint32_t aligned_len = MAXALIGN(r->xl_tot_len);

    if (page->offset + aligned_len > XLOG_PAGE_SIZE)
        return 0;

    uint32_t payload_size = r->xl_tot_len - 24;

    r->payload = (uint8_t *)malloc(payload_size);
    if (!r->payload)
        return -1;

    memcpy(r->payload,
           p + 24,
           payload_size);

    page->offset += aligned_len;

    return 1;
}

// ---------------- PRINT LSN (IMPORTANT FIX) ----------------
static void print_lsn(uint64_t lsn)
{
    printf("%X/%X",
           (uint32_t)(lsn >> 32),
           (uint32_t)(lsn & 0xFFFFFFFF));
}

// ---------------- PRINT ----------------
void print_record(const XLogRecord *r)
{
    printf("\n================ WAL RECORD ================\n");
    printf("Length      : %u\n", r->xl_tot_len);
    printf("Transaction : %u\n", r->xl_xid);

    printf("Prev LSN    : ");
    print_lsn(r->xl_prev);
    printf("\n");

    printf("RMGR        : %s (%u)\n", rmgr_name(r->xl_rmid), r->xl_rmid);
    printf("INFO        : 0x%x\n", r->xl_info);

    if (r->payload && r->xl_rmid == 0)
    {
        printf("   [HEAP RECORD]\n");

        int len = (r->xl_tot_len - 24 < 32)
                    ? (r->xl_tot_len - 24)
                    : 32;

        printf("   Payload (hex): ");
        for (int i = 0; i < len; i++)
            printf("%02X ", r->payload[i]);

        printf("\n   Payload (ascii): ");
        for (int i = 0; i < len; i++)
        {
            char c = r->payload[i];
            printf("%c", (c >= 32 && c <= 126) ? c : '.');
        }
        printf("\n");
    }
}


*/






































































#include "wal_parser.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static uint64_t last_lsn = 0;

//---------------- LSN compare ---------------- 
static int lsn_less(uint64_t a, uint64_t b)
{
    uint32_t a_hi = (uint32_t)(a >> 32);
    uint32_t b_hi = (uint32_t)(b >> 32);

    if (a_hi != b_hi)
        return a_hi < b_hi;

    return (uint32_t)a < (uint32_t)b;
}

// ---------------- Page header ---------------- 
#pragma pack(push, 1)
typedef struct {
    uint16_t xlp_magic;
    uint16_t xlp_info;
    uint32_t xlp_tli;
    uint32_t xlp_pageaddr;
    uint32_t xlp_rem_len;
} XLogPageHeaderData;
#pragma pack(pop)

// ---------------- empty page check ---------------- 


/*int is_empty_page(uint8_t *p) {
    for (int i = 0; i < 32; i++) {
        if (p[i] != 0) {
            return 0;  // Found a non-zero byte, page is not empty
        }
    }
    return 1;  // All bytes are zero
}*/

int is_empty_page(uint8_t *p) {
    // Debugging: Checking the first 32 bytes of the page
    printf("Checking page for emptiness:\n");
    for (int i = 0; i < 32; i++) {
        printf("%02X ", p[i]);
    }
    printf("\n");

    for (int i = 0; i < 32; i++) {
        if (p[i] != 0) {
            return 0;  // Found a non-zero byte, page is not empty
        }
    }
    return 1;  // All bytes are zero
}


// ---------------- helpers ---------------- 

static const char* rmgr_name(uint8_t r)
{
    switch (r)
    {
        case 0: return "HEAP";
        case 1: return "BTREE";
        case 2: return "HASH";
        case 3: return "GIN";
        case 4: return "GIST";
        case 5: return "SEQ";
        case 8: return "XACT";
        case 9: return "CLOG";
        case 10: return "TABLESPACE";
        case 11: return "MULTIXACT";
        case 12: return "RELMAP";
        case 13: return "STANDBY";
        case 14: return "COMMIT_TS";
        case 15: return "REPLORIGIN";
        case 16: return "GENERIC";
        case 17: return "LOGICALMSG";
        default: return "UNKNOWN";
    }
}

static void print_lsn(uint64_t lsn)
{
    printf("%X/%X",
           (uint32_t)(lsn >> 32),
           (uint32_t)(lsn & 0xFFFFFFFF));
}

//-------------- PAGE READER ----------------



int read_wal_page(FILE *f, WalPage *page)
{
    long pos = ftell(f);

    printf("FILE OFFSET: %ld\n", pos);

    if (pos % XLOG_PAGE_SIZE != 0)
    {
        printf("WARNING: misaligned WAL page at %ld\n", pos);
    }

    size_t n = fread(page->data, 1, XLOG_PAGE_SIZE, f);
    if (n != XLOG_PAGE_SIZE)
        return 0;

   

 

   
     if (is_empty_page(page->data))
    {
        printf("Skipping empty WAL page\n");
        return 0;
    }
      printf("RAW PAGE HEADER:\n");
    for (int i = 0; i < 32; i++)
        printf("%02X ", page->data[i]);
    printf("\n");

 page->offset = PAGE_HEADER_SIZE;
    return 1;
}


//--------------- RECORD READER ---------------- 
int read_xlog_record(WalPage *page, XLogRecord *r)
{
    memset(r, 0, sizeof(*r));

    uint8_t *p = page->data + page->offset;

    if (page->offset + sizeof(XLogRecord) > XLOG_PAGE_SIZE)
        return 0;

    XLogRecord h;
    memcpy(&h, p, sizeof(XLogRecord));

    r->xl_tot_len = h.xl_tot_len;
    r->xl_xid     = h.xl_xid;
    r->xl_prev    = h.xl_prev;
    r->xl_info    = h.xl_info;
    r->xl_rmid    = h.xl_rmid;

    if (r->xl_tot_len < 24 || r->xl_tot_len > XLOG_PAGE_SIZE)
        return -1;

    uint32_t aligned_len = MAXALIGN(r->xl_tot_len);

    if (page->offset + aligned_len > XLOG_PAGE_SIZE)
        return 0;

    uint32_t payload_size = r->xl_tot_len - 24;

    r->payload = (uint8_t*)malloc(payload_size);
    if (!r->payload)
        return -1;

    memcpy(r->payload, p + 24, payload_size);

    page->offset += aligned_len;

    return 1;
}

//---------------- PRINT RECORD ---------------- 
void print_record(const XLogRecord *r)
{
    printf("\n================ WAL RECORD ================\n");

    printf("Length      : %u\n", r->xl_tot_len);
    printf("Transaction : %u\n", r->xl_xid);

    printf("Prev LSN    : ");
    print_lsn(r->xl_prev);
    printf("\n");

    printf("RMGR        : %s (%u)\n", rmgr_name(r->xl_rmid), r->xl_rmid);
    printf("INFO        : 0x%x\n", r->xl_info);

    if (r->payload && r->xl_rmid == 0)
    {
        printf("   [HEAP RECORD]\n");

        int len = (r->xl_tot_len - 24 < 32)
                    ? (r->xl_tot_len - 24)
                    : 32;

        printf("   Payload (hex): ");
        for (int i = 0; i < len; i++)
            printf("%02X ", r->payload[i]);

        printf("\n   Payload (ascii): ");
        for (int i = 0; i < len; i++)
        {
            char c = r->payload[i];
            printf("%c", (c >= 32 && c <= 126) ? c : '.');
        }
        printf("\n");
    }

    //---------------- WAL CHAIN CHECK ---------------- 
    if (last_lsn != 0 && lsn_less(r->xl_prev, last_lsn))
    {
        printf("WARNING: broken WAL chain detected\n");
    }

    
    last_lsn = r->xl_prev;
} 


















