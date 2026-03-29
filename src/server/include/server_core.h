#ifndef SERVER_CORE_H
#define SERVER_CORE_H
#include "comm.h"
#include "csapp.h"
#include "global.h"
#include "log.h"
#include "repartition.h"

#include <string.h>

#define SERVER_STORAGE_DIR "./serveur_storage"

size_t read_request(int fd, request_t *req);

int treat_request(int fd, request_t *req, bool is_master);

#endif // SERVER_CORE_H
