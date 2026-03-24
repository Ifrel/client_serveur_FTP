#include "server_core.h"

#include "comm.h"
#include "csapp.h"
#include "global.h"
#include "requete.h"

#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

// ----------------------------------------------------- //

// request_t reqfrombuf(uint8_t *buf)
// {
//     request_t req;
//     size_t off = 0;
//     req.type   = (typereq_t) buf[off++];
//     memcpy(req.file, buf + off, MAXLINE);
//     off += MAXLINE;
//     req.taille = ntohl(buf[off]);
//
//     return req;
// }

// void buffromresp(response_t rep, uint8_t *buf) {
//   size_t off = 0;
//
//
// }
//
//

static inline void get_full_server_path(char *res, char *filename) {
    snprintf(res, MAX_FILENAME, "%s/%s", SERVER_STORAGE_DIR, (filename) ? filename : "");
}

static inline uint32_t get_size_server_path(char *filename) {
    char path[MAX_FILENAME] = {0};
    get_full_server_path(path, filename);
    return file_size(path);
}

static char *current_path = SERVER_STORAGE_DIR;

ssize_t serialiser_reponse(const response_t *rep, void *buffer) {
    const uint8_t *buf  = (const uint8_t *) buffer;
    size_t offset       = 0;
    typeresp_t code_net = htonl(rep->code);

    memcpy((uint8_t *) buf + offset, &code_net, sizeof(rep->code));
    offset += sizeof(rep->code);

    size_t size_net = htonl(rep->filesize);
    memcpy((uint8_t *) buf + offset, &size_net, sizeof(rep->filesize));
    offset += sizeof(rep->filesize);

    memcpy((uint8_t *) buf + offset, rep->message, sizeof(rep->message));
    offset += sizeof(char) * MAX_MSG;

    return (ssize_t) offset;
}

// envoi d'un "header" de réponse
size_t send_resp_hdr(int fd, response_t *rep) {

    uint8_t buf[MAXBUF] = {0};

    serialiser_reponse(rep, buf);
    return rio_writen(fd, buf, sizeof(response_t));

    // size_t n        = 0;
    // typeresp_t code = htonl(rep->code);
    // n += rio_writen(fd, &code, sizeof(rep->code));
    // size_t filesize = htonl(rep->filesize);
    // n += rio_writen(fd, &filesize, sizeof(rep->filesize));
    // return n;
}

// ----------------------------------------------------- //

//
// size_t write_file(FILE *f, uint8_t *buf) {
//   return 0;padding struct size to alignment boundary with 4 bytes [-Werror=padded]
// }
//
size_t get(int fd, request_t *req) {

    // UTILISER MMAP ? ou tout lire d'un coup

    rio_t rio                    = {0};
    char full_path[MAX_FILENAME] = {0};
    get_full_server_path(full_path, req->fichier);

    response_t rep = {0};
    rep.code       = OK;
    rep.filesize   = file_size(full_path);
    send_resp_hdr(fd, &rep);

    int file_fd = Open(full_path, O_RDONLY, 0);
    Lseek(file_fd, req->offset, SEEK_SET);
    Rio_readinitb(&rio, file_fd);

    uint8_t buf[FILE_CHUNK_SIZE] = {0};
    size_t n = req->offset, r = 0;

    while ((r = Rio_readnb(&rio, buf, FILE_CHUNK_SIZE)) > 0) {
        n += r;
        Rio_writen(fd, buf, r);
    }
    return n;
}

size_t put(int fd, request_t *req) {

    char full_path[MAX_FILENAME] = {0};
    get_full_server_path(full_path, req->fichier);

    int flags = O_WRONLY | (!exists(full_path) ? O_CREAT : 0);

    int file_fd = Open(full_path, flags, DEF_MODE);
    Lseek(file_fd, req->offset, SEEK_SET);

    uint8_t buf[FILE_CHUNK_SIZE] = {0};
    size_t n = req->offset, r = 0;

    while ((r = Rio_readn(fd, buf, FILE_CHUNK_SIZE)) > 0) {
        Rio_writen(file_fd, buf, r);
    }

    return n; // TODO à changer
}

int ls(int fd) {
    char cmd[MAX_PATH_LEN] = {0};
    snprintf(cmd, MAX_PATH_LEN, "ls %s", current_path);
    FILE *f_ls      = popen(cmd, "r");
    response_t rep  = {0};
    rep.code        = OK;
    char line[1024] = {0};

    uint8_t buf[MAXBUF] = {0};
    size_t total        = 0;

    while (Fgets(line, sizeof(line), f_ls)) {
        strncat((char *) buf, line, sizeof(buf) - 1 - strlen((char *) buf));
    }
    rep.filesize = strlen((char *) buf);
    send_resp_hdr(fd, &rep);

    Rio_writen(fd, buf, strlen((char *) buf));

    pclose(f_ls);
    return total;
}
//
// int rm(char *filename) {
//   return 0;
// }
//

// ----------------------------------------------------- //

size_t read_request(int fd, request_t *req) {
    ssize_t n           = 0;
    uint8_t buf[MAXBUF] = {0};

    rio_readn(fd, buf, 396);

    n = deserialiser_requete(buf, req);

    // n += Rio_readn(fd, buf, sizeof(req->type));
    // req->type = (typereq_t)ntohl((uint32_t )*buf);
    // n += Rio_readn(fd, &req->fichier, sizeof(req->fichier));
    // n += Rio_readn(fd, &req->utilisateur, sizeof(req->utilisateur));
    // n += Rio_readn(fd, &req->mot_de_passe, sizeof(req->mot_de_passe));
    // n += Rio_readn(fd, buf, sizeof(req->offset));
    // req->offset = ntohl(*buf);
    //
    return n;
}

// ----------------------------------------------------- //

int treat_request(int fd, request_t *req) {

    response_t rep          = {0};
    char path[MAX_FILENAME] = {0};

    // renvoyer l'erreur directement
    switch (req->type) {
        case GET:
        case LS:
        case RM:
        case CD:
            get_full_server_path(path, req->fichier);
            if (!exists(path)) {
                rep.code     = NOT_FOUND;
                rep.filesize = -1;
                char *err    = "No such file or directory";
                strcpy(rep.message, err);
                send_resp_hdr(fd, &rep);
                return -1;
            }
        default:
            break;
    }

    switch (req->type) {
        case GET:
            get(fd, req);
            break;
        case PUT:
            put(fd, req);
            break;
        case LS:
            ls(fd);
            break;
        case RM:
            send_resp_hdr(fd, &rep);
            // rm(req->fichier);
            break;
        case LOGIN:
            send_resp_hdr(fd, &rep);
            break;
        case PWD:
            break;
        case CD:
            break;
        case BYE:
            return 0;
        case MKDIR:
            break;
        case ADDER:
            break;
        case ADDUSER:
            break;
    }

    // request_t req = reqfrombuf(buf);
    return 0;
}

// void envoyer_reponse(int fd) {
//
// }
