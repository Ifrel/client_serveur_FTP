# Projet Client-Serveur FTP

Système de transfert de fichiers personnalisé inspiré du protocole FTP, réalisé dans le cadre de l'UE Introduction aux Systèmes et Réseaux (L3 Informatique).

## Fonctionnalités

### Client
- **Interactif :** Shell personnalisé avec support de la complétion et de l'historique (via fgets).
- **Transferts Robustes :** Découpage en blocs (Question 8) et gestion des pannes avec reprise automatique (Question 10).
- **Statistiques :** Affichage du temps de transfert, du volume et du débit (Question 7).
- **Commandes Avancées :** `ls`, `get`, `put`, `rm`, `pwd`, `cd`, `mkdir`, `adder`, `adduser`.
- **Répartition de Charge :** Gestion des redirections vers des serveurs esclaves (Étape III).

### Serveur
- **Concurrent :** Pool de processus pour gérer plusieurs clients simultanément (Question 3).
- **Nettoyage Propre :** Gestion des signaux (SIGINT) pour fermer les processus fils (Question 4).
- **Mode Esclave :** Enregistrement auprès d'un serveur maître pour la répartition de charge.

## Installation et Compilation

```bash
# Compilation complète (client et serveur)
make

# Compilation avec symboles de debug
make debug

# Lancer la suite de tests du client
make client_test
```

## Utilisation

### Lancer le Serveur
```bash
# Lancement par défaut sur le port 2121
./server

# Lancement avec un pool de 10 processus
./server -p 10
```

### Lancer le Client
```bash
./client <host> [port]
```
Une fois connecté, vous pouvez taper `help` pour voir la liste des commandes disponibles.

## Structure du Projet
- `src/client/` : Code source du client FTP.
- `src/server/` : Code source du serveur FTP.
- `src/lib/` : Bibliothèques communes (protocole, logs, wrappers réseau).
- `client_storage/` : Répertoire de travail par défaut du client.
- `serveur_storage/` : Répertoire de travail par défaut du serveur.
