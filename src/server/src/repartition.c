#include "repartition.h"

#include "comm.h"
#include "csapp.h"
#include "debug.h"
#include "global.h"
#include "log.h"

#include <assert.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static_assert(NB_SLAVES <= 10, "NB_SLAVES is capped at 10");

static slave_t slave_table[NB_SLAVES] = {0};
static master_t master_infos          = {0};
static size_t nb_slaves               = 0;
static int current_slave              = -1;

static inline int inc(void) {
    return ((current_slave++) % nb_slaves);
}

static __unused void print_slave_table(void) {
    for (size_t i = 0; i < NB_SLAVES; i++) {
        if (strcmp(slave_table[i].addr, "") == 0) {
            continue;
        }
        printf("%ld='%s'\n", i, slave_table[i].addr);
    }
}

static void dump_slave_table(bool unlock_after) {
    debug("writing to slave table from pid '%d'\n", getpid());
    int fd = Open(SLAVES_DATA_FILE, O_CREAT | O_WRONLY | O_TRUNC, DEF_MODE);
    lockf(fd, F_LOCK, 0);
    char int_to_str[MAXLINE] = {0};
    sprintf(int_to_str, "%d", current_slave);
    Write(fd, int_to_str, strlen(int_to_str));
    Write(fd, "\n", 1);
    for (size_t i = 0; i < NB_SLAVES; i++) {
        if (strcmp(slave_table[i].addr, "") == 0) {
            continue;
        }

        sprintf(int_to_str, "%ld", i);
        Write(fd, int_to_str, strlen(int_to_str));
        Write(fd, "\n", 1);
        Write(fd, slave_table[i].addr, strlen(slave_table[i].addr));
        Write(fd, "\n", 1);
    }
    if (unlock_after) {
        lockf(fd, F_ULOCK, 0);
        Close(fd);
    }
    do_debug(printf("[%d] slave table write\n", getpid()); print_slave_table());
}

static void read_slave_table(bool unlock_after) {
    debug("reading slave table from pid '%d'\n", getpid());
    char buf[ADDR_LEN] = {0};
    int fd             = Open(SLAVES_DATA_FILE, O_CREAT | O_RDONLY, DEF_MODE);
    // lockf(fd, F_LOCK, 0);
    rio_t riobuf;
    Rio_readinitb(&riobuf, fd);
    Rio_readlineb(&riobuf, buf, MAXLINE);
    current_slave = atoi(buf);
    int i         = 0;
    int last_pos;
    while (Rio_readlineb(&riobuf, buf, ADDR_LEN) > 0) {
        last_pos = strlen(buf) - 1;
        if (buf[last_pos] == '\n') {
            buf[last_pos] = '\0';
        }

        int idx = atoi(buf);
        Rio_readlineb(&riobuf, buf, ADDR_LEN);
        last_pos = strlen(buf) - 1;
        if (buf[last_pos] == '\n') {
            buf[last_pos] = '\0';
        }

        strncpy(slave_table[idx].addr, buf, strlen(buf));

        i++;
    }
    nb_slaves = i / 2;
    debug("there is '%ld' slaves from file\n", nb_slaves);
    if (unlock_after) {
        // lockf(fd, F_ULOCK, 0);
        Close(fd);
    }

    do_debug(printf("[%d] slave table read\n", getpid()); print_slave_table());
}

size_t get_nb_slaves(void) {
    read_slave_table(true);
    return nb_slaves;
}

void send_addr(int fd, char *hostname, int port) {

    char buf[ADDR_LEN] = {0};
    snprintf(buf, ADDR_LEN, "%s:%d", hostname, port);
    debug("addr buf content: %s\n", buf);
    Rio_writen(fd, buf, ADDR_LEN);
}

void read_addr(int fd, char *hostname, int *port) {

    char buf[ADDR_LEN] = {0};
    char *h            = hostname;
    char *p            = buf;
    Rio_readn(fd, buf, ADDR_LEN);
    debug("addr buf content: %s\n", buf);
    while (*p != ':') {
        *h++ = *p;
        p++;
    }
    *h = '\0';

    p++;
    sscanf(p, "%d", port);
    // sscanf(buf, "%s:%d", hostname, port);
    debug("host is %s\n", hostname);
    debug("port is %d\n", *port);
}

slave_t *get_slave_by_num(size_t i) {
    read_slave_table(true);
    if (i >= nb_slaves) {
        return NULL;
    }
    return &(slave_table[i]);
}

slave_t *get_current_slave(void) {
    read_slave_table(true);
    if (current_slave == -1) {
        return NULL;
    }
    return &(slave_table[current_slave]);
}

slave_t *get_next_slave(void) {
    read_slave_table(true);
    if (current_slave == -1) {
        return NULL;
    }
    inc();  // Increment current_slave
    dump_slave_table(true);  // Save updated current_slave to file
    return &(slave_table[current_slave % nb_slaves]);
}

void add_slave(int i, char *hostname, int port) {
    LOG_INFO("adding slave (%s:%d)\n", hostname, port);
    read_slave_table(true);
    if (nb_slaves + 1 == NB_SLAVES)
        return;
    snprintf(slave_table[i].addr, sizeof(char) * ADDR_LEN, "%s:%d", hostname, port);
    nb_slaves++;
    dump_slave_table(true);
}

void remove_slave(int i) {

    LOG_INFO("removing slave '%d'\n");
    read_slave_table(true);
    char *e = "";
    strncpy(slave_table[i].addr, e, ADDR_LEN);
    nb_slaves--;
    dump_slave_table(true);
}

void add_master(int fd) {
    // if (nb_slave + 1 == NB_SLAVES)
    //     return;
    // slave_table[nb_slave++].infos = get_server_infos(hostname, port);
    master_infos.master_fd = fd;
}
