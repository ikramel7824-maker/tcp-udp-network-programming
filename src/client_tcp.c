#define _POSIX_C_SOURCE 200809L
#include <stdio.h>      /* printf, fprintf, perror */
#include <stdlib.h>     /* exit, EXIT_FAILURE */
#include <string.h>     /* memset, strlen */
#include <unistd.h>     /* close, read, write */
#include <stdint.h>     /* uint32_t */
#include <time.h>       /* clock_gettime, struct timespec */

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>      /* getaddrinfo */
#include <arpa/inet.h>  /* htonl, ntohl */

/*
 * Client TCP (version améliorée)
 * ------------------------------
 * Ce programme implémente la partie cliente d'une communication
 * orientée connexion (TCP).
 *
 * Améliorations apportées par rapport à une implémentation minimale :
 *  - résolution moderne du serveur avec getaddrinfo (recommandée POSIX),
 *  - port paramétrable via la ligne de commande,
 *  - mesure du temps de saisie du message par l'utilisateur,
 *  - envoi de données structurées (message + temps de saisie).
 */

#define DEFAULT_PORT "9600"   /* Port par défaut du serveur */
#define SIZE 100              /* Taille maximale du message */

/*
 * Structure représentant la requête envoyée au serveur.
 * Elle contient :
 *  - le temps de saisie du message (en millisecondes),
 *  - la chaîne de caractères saisie par l'utilisateur.
 *
 * Le champ typing_ms est envoyé en ordre réseau (htonl).
 */
typedef struct {
    uint32_t typing_ms;      /* temps de saisie en millisecondes */
    char msg[SIZE];          /* message zéro-terminé */
} request_t;

/*
 * Calcule la différence en millisecondes entre deux instants t0 et t1.
 * Les instants sont fournis sous forme de struct timespec.
 */
static uint32_t diff_ms(struct timespec t0, struct timespec t1) {
    long sec = t1.tv_sec - t0.tv_sec;
    long nsec = t1.tv_nsec - t0.tv_nsec;
    long ms = sec * 1000 + nsec / 1000000;

    if (ms < 0) ms = 0;
    if (ms > 0xFFFFFFFFL) ms = 0xFFFFFFFFL;

    return (uint32_t)ms;
}

/*
 * write_full :
 * Écrit exactement n octets sur une socket TCP.
 * En TCP, un appel à write peut n'écrire qu'une partie des données,
 * d'où la nécessité de boucler jusqu'à l'envoi complet.
 */
static int write_full(int fd, const void *buf, size_t n) {
    size_t sent = 0;
    const char *p = (const char *)buf;

    while (sent < n) {
        ssize_t w = write(fd, p + sent, n - sent);
        if (w < 0) {
            return -1;  /* erreur d'écriture */
        }
        sent += (size_t)w;
    }
    return 0;
}

/*
 * read_full :
 * Lit exactement n octets depuis une socket TCP.
 * La fonction boucle tant que toutes les données attendues
 * n'ont pas été reçues.
 */
static int read_full(int fd, void *buf, size_t n) {
    size_t got = 0;
    char *p = (char *)buf;

    while (got < n) {
        ssize_t r = read(fd, p + got, n - got);
        if (r == 0) {
            return 0;   /* connexion fermée par le serveur */
        }
        if (r < 0) {
            return -1;  /* erreur de lecture */
        }
        got += (size_t)r;
    }
    return 1;
}

int main(int argc, char *argv[]) {

    /* Vérification des arguments de la ligne de commande */
    if (argc < 2) {
        fprintf(stderr, "Usage : %s <nom_serveur> [port]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *host = argv[1];                     /* nom ou IP du serveur */
    const char *port = (argc >= 3) ? argv[2] : DEFAULT_PORT;

    /* ------------------------------------------------------------------ */
    /* Résolution du nom du serveur avec getaddrinfo                      */
    /* Méthode moderne et portable, recommandée par POSIX                 */
    /* ------------------------------------------------------------------ */
    struct addrinfo hints, *res, *rp;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;        /* IPv4 */
    hints.ai_socktype = SOCK_STREAM;  /* TCP */

    int err = getaddrinfo(host, port, &hints, &res);
    if (err != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(err));
        exit(EXIT_FAILURE);
    }

    /* ------------------------------------------------------------------ */
    /* Création de la socket et connexion au serveur                      */
    /* On parcourt la liste des adresses retournées par getaddrinfo       */
    /* ------------------------------------------------------------------ */
    int sockfd = -1;
    for (rp = res; rp != NULL; rp = rp->ai_next) {
        sockfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sockfd < 0) continue;

        if (connect(sockfd, rp->ai_addr, rp->ai_addrlen) == 0)
            break;  /* connexion réussie */

        close(sockfd);
        sockfd = -1;
    }
    freeaddrinfo(res);

    if (sockfd < 0) {
        perror("Erreur connect");
        exit(EXIT_FAILURE);
    }

    printf("Connecté au serveur %s:%s\n", host, port);

    /* ------------------------------------------------------------------ */
    /* Mesure du temps de saisie du message                                */
    /* ------------------------------------------------------------------ */
    request_t req;
    memset(&req, 0, sizeof(req));

    struct timespec t0, t1;

    printf("Entrez un message : ");
    fflush(stdout);

    /* Début de la mesure */
    clock_gettime(CLOCK_MONOTONIC, &t0);

    if (fgets(req.msg, SIZE, stdin) == NULL) {
        fprintf(stderr, "Erreur lecture clavier\n");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    /* Fin de la mesure */
    clock_gettime(CLOCK_MONOTONIC, &t1);

    /* Suppression du caractère '\n' final si présent */
    size_t L = strlen(req.msg);
    if (L > 0 && req.msg[L - 1] == '\n') {
        req.msg[L - 1] = '\0';
    }

    /* Calcul et conversion du temps de saisie en ordre réseau */
    uint32_t typing = diff_ms(t0, t1);
    req.typing_ms = htonl(typing);

    /* ------------------------------------------------------------------ */
    /* Envoi de la requête (message + temps de saisie) au serveur         */
    /* ------------------------------------------------------------------ */
    if (write_full(sockfd, &req, sizeof(req)) < 0) {
        perror("Erreur write");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    /* ------------------------------------------------------------------ */
    /* Réception de la réponse du serveur (echo de la structure)          */
    /* ------------------------------------------------------------------ */
    request_t rep;
    int rr = read_full(sockfd, &rep, sizeof(rep));
    if (rr <= 0) {
        if (rr < 0) perror("Erreur read");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    rep.msg[SIZE - 1] = '\0';
    printf("Réponse du serveur : \"%s\" (temps de saisie envoyé : %u ms)\n",
           rep.msg, (unsigned)ntohl(rep.typing_ms));

    /* Fermeture de la socket */
    close(sockfd);
    return 0;
}
