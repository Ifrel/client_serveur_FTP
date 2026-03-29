#ifndef REDIRECTION_H
#define REDIRECTION_H
#include "comm.h"
#include "csapp.h"
#include "global.h"


#define SLAVES_DATA_FILE ".slaves"
#define NB_SLAVES 10

typedef struct {
    // struct sockaddr_in infos;
    char addr[ADDR_LEN];
    int slave_fd;
} slave_t;

typedef struct {
    int master_fd;
} master_t;

void send_addr(int fd, char *hostname, int port);

void read_addr(int fd, char*hostname, int *port);

slave_t *get_current_slave(void);

slave_t *get_next_slave(void);

size_t get_nb_slaves(void);

slave_t *get_slave_by_num(size_t i);

void add_slave(int i, char *hostname, int port);

void remove_slave(int i);

void add_master(int fd);

#endif // REDIRECTION_H
