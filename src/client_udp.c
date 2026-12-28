#include <stdio.h>      /* printf, perror */
#include <stdlib.h>     /* exit, EXIT_FAILURE */
#include <string.h>     /* memset, memcpy, strlen */
#include <unistd.h>     /* close */
#include <sys/socket.h> /* socket, sendto, recvfrom */
#include <netinet/in.h> /* sockaddr_in */
#include <arpa/inet.h>  /* inet_ntoa */
#include <netdb.h>      /* gethostbyname */

/*
 * Client UDP
 * ----------
 * Ce programme met en œuvre la partie cliente d'une communication
 * orientée datagrammes (UDP).
 * Le client lit une chaîne de caractères au clavier, puis l'envoie
 * au serveur UDP sur le port 9600.
 * Le serveur renvoie un accusé de réception (ACK), que le client affiche.
 */

#define PORT 9600       /* Port du serveur */
#define SIZE 100        /* Taille maximale du message */

int main(int argc, char *argv[]) {

    int sockfd;                         /* Descripteur de la socket UDP */
    struct sockaddr_in serv_addr;       /* Adresse du serveur */
    struct hostent *host;               /* Informations sur le serveur */
    char buffer[SIZE];                  /* Buffer pour le message */
    socklen_t serv_len;                 /* Taille de l'adresse serveur */

    /* ------------------------------------------------------------------ */
    /* Vérification des arguments de la ligne de commande                  */
    /* Le client attend le nom ou l'adresse IP du serveur                  */
    /* ------------------------------------------------------------------ */
    if (argc < 2) {
        fprintf(stderr, "Usage : %s <nom_serveur>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    /* ------------------------------------------------------------------ */
    /* Résolution du nom du serveur                                        */
    /* gethostbyname permet d'obtenir l'adresse IP à partir d'un nom       */
    /* ------------------------------------------------------------------ */
    host = gethostbyname(argv[1]);
    if (host == NULL) {
        perror("Erreur gethostbyname");
        exit(EXIT_FAILURE);
    }

    /* ------------------------------------------------------------------ */
    /* Création de la socket UDP                                           */
    /* AF_INET : IPv4                                                      */
    /* SOCK_DGRAM : communication UDP                                      */
    /* ------------------------------------------------------------------ */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Erreur socket");
        exit(EXIT_FAILURE);
    }

    /* ------------------------------------------------------------------ */
    /* Initialisation de la structure d'adresse du serveur                 */
    /* ------------------------------------------------------------------ */
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    memcpy(&serv_addr.sin_addr,
           host->h_addr_list[0],
           host->h_length);

    serv_len = sizeof(serv_addr);

    /* ------------------------------------------------------------------ */
    /* Lecture d'une ligne au clavier                                      */
    /* ------------------------------------------------------------------ */
    printf("Entrez un message : ");
    if (fgets(buffer, SIZE, stdin) == NULL) {
        fprintf(stderr, "Erreur de lecture clavier\n");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    /* ------------------------------------------------------------------ */
    /* Envoi du message au serveur                                         */
    /* ------------------------------------------------------------------ */
    if (sendto(sockfd, buffer, strlen(buffer) + 1, 0,
               (struct sockaddr*)&serv_addr, serv_len) < 0) {
        perror("Erreur sendto");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Message envoyé au serveur.\n");

    /* ------------------------------------------------------------------ */
    /* Réception de l'accusé de réception (ACK) du serveur                 */
    /* ------------------------------------------------------------------ */
    memset(buffer, 0, sizeof(buffer));
    if (recvfrom(sockfd, buffer, SIZE - 1, 0,
                 (struct sockaddr*)&serv_addr, &serv_len) < 0) {
        perror("Erreur recvfrom");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Réponse du serveur : %s\n", buffer);

    /* ------------------------------------------------------------------ */
    /* Fermeture de la socket                                              */
    /* ------------------------------------------------------------------ */
    close(sockfd);
    return 0;
}
