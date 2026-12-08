#ifndef TAIDA_STATUS_FRAMES_H
#define TAIDA_STATUS_FRAMES_H

/* Only PCS master read threads register. Reset on each new TCP connection. */
void taida_status_reader_connected(int pcs, int fd);
void taida_status_read_tx(int fd, const unsigned char request[12], int written);
void taida_status_read_rx(int fd, const unsigned char *bytes, int length);
void taida_status_log_snapshot(unsigned group, unsigned command, unsigned attempt,
                               const char *phase);
#endif
