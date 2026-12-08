#include "main.h"
#include "taida_status_frames.h"
#include "log.h"
#include <inttypes.h>
#include <pthread.h>
#include <string.h>
#include <time.h>

enum { STATUS_RX_BYTES = 9 + 2 * PCS_Master_Taida_size3, MAX_TCP_ADU = 260 };

typedef struct {
    struct timespec timestamp;
    unsigned size;
    unsigned char bytes[STATUS_RX_BYTES];
} StatusFrame;

typedef struct {
    StatusFrame tx, rx;
} MasterFrames;

static MasterFrames latest[2];
static pthread_mutex_t frames_lock = PTHREAD_MUTEX_INITIALIZER;

/* Temporary TCP framing state belongs to the reader thread, not to the history. */
static __thread struct {
    bool enabled;
    int fd;
    unsigned group, used;
    unsigned char partial[MAX_TCP_ADU];
} reader;

static unsigned read_u16(const unsigned char *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

void taida_status_reader_connected(int pcs, int fd)
{
    reader.enabled = pcs == 0 || pcs == 2;
    if (!reader.enabled) return;
    reader.fd = fd;
    reader.group = pcs / 2;
    reader.used = 0;
    pthread_mutex_lock(&frames_lock);
    memset(&latest[reader.group], 0, sizeof(MasterFrames));
    pthread_mutex_unlock(&frames_lock);
}

static void save_frame(StatusFrame *slot, const unsigned char *bytes, unsigned size)
{
    struct timespec timestamp;
    clock_gettime(CLOCK_REALTIME, &timestamp);
    pthread_mutex_lock(&frames_lock);
    slot->timestamp = timestamp;
    slot->size = size;
    memcpy(slot->bytes, bytes, size);
    pthread_mutex_unlock(&frames_lock);
}

void taida_status_read_tx(int fd, const unsigned char p[12], int written)
{
    if (!reader.enabled || fd != reader.fd || written != 12) return;
    if (p[6] == PCS_Taida_SLAVE_ADDR && p[7] == 4 &&
        read_u16(p + 8) == PCS_Master_Taida_addr3 && read_u16(p + 10) == PCS_Master_Taida_size3)
        save_frame(&latest[reader.group].tx, p, 12);
}

void taida_status_read_rx(int fd, const unsigned char *bytes, int length)
{
    if (!reader.enabled || fd != reader.fd) return;
    for (int i = 0; i < length; ++i) {
        unsigned char *p = reader.partial;
        p[reader.used++] = bytes[i];
        if (reader.used < 6) continue;
        unsigned size = 6 + read_u16(p + 4);
        if (read_u16(p + 2) != 0 || size < 8 || size > MAX_TCP_ADU) {
            reader.enabled = false;
            LOG_WARN("[BlackStart][G%u] invalid MBAP header; status capture paused until reconnect",
                     reader.group + 1);
            return;
        }
        if (reader.used != size) continue;
        /* The read client uses the starting address as its transaction ID. */
        if (read_u16(p) == PCS_Master_Taida_addr3 && p[6] == PCS_Taida_SLAVE_ADDR &&
            ((size == STATUS_RX_BYTES && p[7] == 4 && p[8] == size - 9) ||
             (size == 9 && p[7] == 0x84)))
            save_frame(&latest[reader.group].rx, p, size);
        reader.used = 0;
    }
}

static void log_frame(unsigned group, unsigned command, unsigned attempt,
                      const char *phase, const char *direction, const StatusFrame *frame)
{
    char hex[3 * STATUS_RX_BYTES + 1] = "";
    for (unsigned i = 0; i < frame->size; ++i)
        snprintf(hex + 3 * i, 4, "%02X ", frame->bytes[i]);
    LOG_INFO("[BlackStart][G%u] CLEAR_FAULT cmd=%u attempt=%u %s FC04_%s "
             "captured_epoch=%" PRId64 ".%09ld bytes=%u raw=%s",
             group + 1, command, attempt, phase, direction,
             (int64_t)frame->timestamp.tv_sec, frame->timestamp.tv_nsec,
             frame->size, frame->size ? hex : "none");
}

void taida_status_log_snapshot(unsigned group, unsigned command, unsigned attempt,
                               const char *phase)
{
    if (group >= 2) return;
    pthread_mutex_lock(&frames_lock);
    MasterFrames snapshot = latest[group];
    pthread_mutex_unlock(&frames_lock);
    log_frame(group, command, attempt, phase, "TX", &snapshot.tx);
    log_frame(group, command, attempt, phase, "RX", &snapshot.rx);
}
