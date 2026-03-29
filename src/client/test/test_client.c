#include "client_core.h"
#include "colors.h"
#include "comm.h"
#include "gestion_pane.h"
#include "log.h"
#include "requete.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// --- Macros pour l'affichage des tests ---
#define TEST_START(name) printf("%s[TEST] %s...%s ", CYAN, name, RESET)
#define TEST_PASS() printf("%s  [OK] Passé%s\n", GREEN, RESET)
#define TEST_FAIL(msg)                                                                                                                               \
    do {                                                                                                                                             \
        printf("%s  [ERREUR] %s%s\n", RED, msg, RESET);                                                                                              \
        exit(1);                                                                                                                                     \
    } while (0)
#define SECTION(name) printf("\n%s=== %s ===%s\n", MAGENTA, name, RESET)

/**
 * @brief Test du parseur de commandes (requete.c)
 */
void test_parser_exhaustif() {
    SECTION("TEST DU PARSEUR DE COMMANDES");
    request_t req;
    char buf[1024];

    // Test GET
    TEST_START("Commande GET");
    strcpy(buf, "get rapport.pdf");
    if (parser_commande(buf, &req) != 0 || req.type != GET || strcmp(req.fichier, "rapport.pdf") != 0)
        TEST_FAIL("Échec du parsing de GET");
    TEST_PASS();

    // Test LS
    TEST_START("Commande LS");
    strcpy(buf, "ls");
    if (parser_commande(buf, &req) != 0 || req.type != LS)
        TEST_FAIL("Échec du parsing de LS");
    TEST_PASS();

    // Test PWD
    TEST_START("Commande PWD");
    strcpy(buf, "pwd");
    if (parser_commande(buf, &req) != 0 || req.type != PWD)
        TEST_FAIL("Échec du parsing de PWD");
    TEST_PASS();

    // Test CD
    TEST_START("Commande CD");
    strcpy(buf, "cd /var/www");
    if (parser_commande(buf, &req) != 0 || req.type != CD || strcmp(req.fichier, "/var/www") != 0)
        TEST_FAIL("Échec du parsing de CD");
    TEST_PASS();

    // Test MKDIR
    TEST_START("Commande MKDIR");
    strcpy(buf, "mkdir images");
    if (parser_commande(buf, &req) != 0 || req.type != MKDIR || strcmp(req.fichier, "images") != 0)
        TEST_FAIL("Échec du parsing de MKDIR");
    TEST_PASS();

    // Test RM
    TEST_START("Commande RM");
    strcpy(buf, "rm old.txt");
    if (parser_commande(buf, &req) != 0 || req.type != RM || strcmp(req.fichier, "old.txt") != 0)
        TEST_FAIL("Échec du parsing de RM");
    TEST_PASS();

    // Test ADDER (Arguments multiples)
    TEST_START("Commande ADDER");
    strcpy(buf, "adder ?10&20&30");
    if (parser_commande(buf, &req) != 0 || req.type != ADDER || strcmp(req.fichier, "?10&20&30") != 0)
        TEST_FAIL("Échec du parsing de ADDER");
    TEST_PASS();

    // Test ADDUSER
    TEST_START("Commande ADDUSER");
    strcpy(buf, "adduser admin&password123");
    if (parser_commande(buf, &req) != 0 || req.type != ADDUSER || strcmp(req.utilisateur, "admin") != 0
        || strcmp(req.mot_de_passe, "password123") != 0)
        TEST_FAIL("Échec du parsing de ADDUSER");
    TEST_PASS();

    // Test Commandes invalides
    TEST_START("Commandes invalides");
    strcpy(buf, "unknown_cmd");
    if (parser_commande(buf, &req) != -1)
        TEST_FAIL("Une commande inconnue a été acceptée");
    strcpy(buf, "");
    if (parser_commande(buf, &req) != -1)
        TEST_FAIL("Une commande vide a été acceptée");
    TEST_PASS();
}

/**
 * @brief Test de la sérialisation (comm.h & requete.c)
 */
void test_serialization() {
    SECTION("TEST DE SÉRIALISATION / DÉSÉRIALISATION");

    TEST_START("Requête (Request)");
    request_t req_in, req_out;
    uint8_t buffer[1024];

    init_requete(&req_in);
    req_in.type = LOGIN;
    strcpy(req_in.utilisateur, "alice");
    strcpy(req_in.mot_de_passe, "secret123");
    req_in.offset = 500;
    req_in.taille = 1500;
    strcpy(req_in.fichier, "data.bin");

    ssize_t n = serialiser_requete(&req_in, buffer);
    if (n <= 0)
        TEST_FAIL("Erreur de sérialisation de la requête");

    deserialiser_requete(buffer, &req_out);
    if (req_in.type != req_out.type || strcmp(req_in.utilisateur, req_out.utilisateur) != 0 || req_in.offset != req_out.offset
        || req_in.taille != req_out.taille || strcmp(req_in.fichier, req_out.fichier) != 0)
        TEST_FAIL("Incohérence après désérialisation de la requête");
    TEST_PASS();

    TEST_START("Réponse (Response)");
    response_t resp_out;
    uint32_t code_net = htonl(OK);
    uint32_t size_net = htonl(123456);
    char *msg         = "Tout est OK";

    memset(buffer, 0, 1024);
    memcpy(buffer, &code_net, 4);
    memcpy(buffer + 4, &size_net, 4);
    memcpy(buffer + 8, msg, strlen(msg));

    deserialiser_response(buffer, &resp_out);
    if (resp_out.code != OK || resp_out.filesize != 123456 || strcmp(resp_out.message, msg) != 0)
        TEST_FAIL("Incohérence après désérialisation de la réponse");
    TEST_PASS();
}

/**
 * @brief Test de la gestion des pannes (gestion_pane.c)
 */
void test_gestion_pane() {
    SECTION("TEST DE GESTION DES PANNES ET REPRISES");

    // S'assurer que le dossier de stockage existe pour le test
    mkdir(CLIENT_STORAGE_DIR, 0700);
    const char *failed_file = CLIENT_STORAGE_DIR "failed_downloads.txt";
    unlink(failed_file); // Supprimer le fichier s'il existe

    TEST_START("Enregistrement d'échec");
    if (enregistrer_echec_telechargement("interrompu.zip", 1024, 5000) != 0)
        TEST_FAIL("Erreur lors de l'enregistrement de l'échec");
    TEST_PASS();

    TEST_START("Récupération d'infos");
    file_download_t *info = obtenir_infos_fichier("interrompu.zip");
    if (!info || info->offset != 1024 || info->filesize != 5000)
        TEST_FAIL("Informations de téléchargement non retrouvées ou incorrectes");
    TEST_PASS();

    TEST_START("Mise à jour du fichier disque");
    if (miseAjour_fichier_echec_telechargement() != 0)
        TEST_FAIL("Erreur lors de l'écriture du fichier d'échec");

    // Vérifier si le fichier existe
    if (access(failed_file, F_OK) != 0)
        TEST_FAIL("Le fichier failed_downloads.txt n'a pas été créé");
    TEST_PASS();

    TEST_START("Chargement depuis le disque");
    // On simule un redémarrage en rechargeant le tableau
    if (charger_tableau_telechargement() != 0)
        TEST_FAIL("Erreur lors du rechargement du tableau");

    info = obtenir_infos_fichier("interrompu.zip");
    if (!info || info->offset != 1024)
        TEST_FAIL("Données perdues après rechargement");
    TEST_PASS();

    // Nettoyage
    unlink(failed_file);
}

/**
 * @brief Test du mécanisme de redirection (client_core.c)
 */
void test_redirection() {
    SECTION("TEST DU MÉCANISME DE REDIRECTION");

    client_context_t context;
    context.clientfd = -1;
    response_t resp;
    request_t req;
    init_requete(&req);

    TEST_START("Redirection malformée (sans port)");
    resp.code = REDIRECTION;
    strcpy(resp.message, "127.0.0.1"); // Format invalide
    if (reconnection(&context, &resp) != -1)
        TEST_FAIL("Une redirection sans port a été acceptée (cela aurait dû échouer)");
    TEST_PASS();

    TEST_START("Redirection avec hôte invalide");
    resp.code = REDIRECTION;
    strcpy(resp.message, "serveur-imaginaire-qui-n-existe-pas:2121");
    // Doit échouer car l'hôte est inconnu, mais doit être parsé correctement
    if (reconnection(&context, &resp) != -1)
        TEST_FAIL("La reconnexion a réussi sur un hôte inexistant ?!");
    TEST_PASS();

    TEST_START("Déclenchement via traiter_reponse");
    resp.code = REDIRECTION;
    strcpy(resp.message, "localhost:9999");
    // On vérifie juste que le flux ne crash pas (reconnection sera appelé)
    traiter_reponse(&context, &resp, &req);
    TEST_PASS();

    TEST_START("Reconnection au serveur FTP (localhost:2121)");
    resp.code = REDIRECTION;
    strcpy(resp.message, "localhost:2121");
    // On vérifie juste que le flux ne crash pas (reconnection sera appelé)
    traiter_reponse(&context, &resp, &req);
    TEST_PASS();
}

int main() {
    printf("\n%s******************************************%s\n", YELLOW, RESET);
    printf("%s*       SUITE DE TESTS CLIENT FTP        *%s\n", YELLOW, RESET);
    printf("%s******************************************%s\n", YELLOW, RESET);

    log_init("test_detail.log");

    test_parser_exhaustif();
    test_serialization();
    test_gestion_pane();
    test_redirection();

    log_close();

    printf("\n%s******************************************%s\n", GREEN, RESET);
    printf("%s*   TOUS LES TESTS ONT RÉUSSI ! (^_^)    *%s\n", GREEN, RESET);
    printf("%s******************************************%s\n\n", GREEN, RESET);

    return 0;
}
