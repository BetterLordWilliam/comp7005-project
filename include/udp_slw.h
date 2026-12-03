#ifndef UDP_SLW
#define UDP_SLW

/*
Implementation Notes & Resources
Will Otterbein

Useful Resources

- https://www.rfc-editor.org/info/rfc1982/
    - serial number arithmetic
    - comparison of ACK / SEQ numbers useful to simplify window operations
    - example 5.2 is my exact use case regarding serial arithmetic
*/

#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <arpa/inet.h>
#include <math.h>

#ifdef UDP_DEBUG
#include <assert.h>
#endif

#include "common.h"


#define SLW_HEADER          ((uint16_t)7)
#define SLW_MAX_PAYLOAD     (BUFFER_SIZE - SLW_HEADER)
#define SLW_MAX_SLOTS       (256)
#define SLW_MAX_WIND_LEN    ((SLW_MAX_SLOTS/2) - 1)
#define SLW_MIN_TIMEOUT_MS  (50)
#define SLW_MAX_TIMEOUT_MS  (4000)

typedef enum slw_error_code {
    SLW_OK = 0,
    SLW_ERROR       = -1,
    SLW_EWOULDBLOCK = -3,
    SLW_EBUFSIZE    = -2
} slw_code_t;


typedef struct slw_packet {
    uint8_t id;
    uint8_t ack;
    uint8_t flags;
    uint16_t checksum;
    uint16_t length;
    char data[SLW_MAX_PAYLOAD];
} slw_packet_t;

#define SLW_F_ACK   (1)
#define SLW_F_DAT   (1 << 1)


typedef struct slw_window {
    slw_packet_t* packets;
    int* slot_filled;       /* indicates packet @ matching index present */
    time_t* senttime;       /* senttime for packet at matching index */
    int slots;
    int length;
    int base;
    int next;
    int ack;
} slw_window_t;


typedef struct slw_state {
    int fd;
    int slots;
    time_t timeout;
    time_t senttime;
    time_t srtt;
    time_t rttv;
    time_t rtt;
    int timeoutdur;
    slw_window_t sndwind;
    slw_window_t rcvwind;
} slw_state_t;



int slw_init(slw_state_t* state, int fd, int window_length, int timeoutdur);

void slw_free(slw_state_t* state);



ssize_t slw_send(slw_state_t* state, const char* buf, size_t bufsize,
    const struct sockaddr* socka, socklen_t sockalen);

ssize_t slw_recv(slw_state_t* state, char* buf, size_t bufSize);

int slw_process(slw_state_t* state,
    struct sockaddr* socka, socklen_t* sockalen);

/*
int slw_retransmit(slw_state_t* state,
    const struct sockaddr* dest_addr, socklen_t addrlen);
*/

int slw_window_empty(slw_window_t* wind);

#endif

