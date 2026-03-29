---
title: "Rapport Technique : Système de Transfert de Fichiers Distribué"
subtitle: "Introduction aux Systèmes et Réseaux - L3 Informatique"
author: 
  - "Ifrel Rinel MAKOUNDIKA"
  - "Arthur D'HERIN"
  - "Groupe 1"
date: \today

documentclass: report
classoption:
  - 11pt
  - a4paper

# Font settings
mainfont: "DejaVu Serif" 
monofont: "DejaVu Sans Mono" 

geometry:
  - top=2cm
  - bottom=2cm
  - left=2cm
  - right=2cm

toc: true
toc-depth: 3
number-sections: true
colorlinks: true
highlight-style: tango

header-includes:
  # --- PACKAGES ---
  - \usepackage{xcolor}
  - \usepackage{tcolorbox}
  - \tcbuselibrary{skins, breakable}
  - \usepackage{fancyhdr}
  - \usepackage{setspace}
  - \usepackage{hyperref}
  - \usepackage{sectsty}
  - \usepackage{fvextra}

  # --- COLORS ---
  - \definecolor{mainblue}{HTML}{1F4FD8}
  - \definecolor{softgray}{HTML}{F5F6FA}
  - \definecolor{codebg}{HTML}{F0F0F0}
  - \definecolor{darkgray}{HTML}{2F3640}
  - \definecolor{alertred}{HTML}{C0392B}
  - \definecolor{successgreen}{HTML}{27AE60}
  - \definecolor{alertyellow}{HTML}{F1C40F}
  - \definecolor{bordergray}{HTML}{E1E1E1}

  # --- HYPERLINKS ---
  - \hypersetup{linkcolor=mainblue, urlcolor=mainblue, citecolor=mainblue}

  # --- PAGE HEADER/FOOTER ---
  - \pagestyle{fancy}
  - \fancyhf{}
  - \fancyhead[L]{\textbf{\textcolor{mainblue}{Compte-Rendu de TP}}}
  - \fancyhead[R]{\textcolor{darkgray}{L3 Informatique}}
  - \fancyfoot[C]{\thepage}
  - \renewcommand{\headrulewidth}{0.4pt}

  # --- TITLES (Sectsty) ---
  - \chapterfont{\color{mainblue}\huge\bfseries}
  - \sectionfont{\color{darkgray}\Large\bfseries}
  - \subsectionfont{\color{mainblue}\large\bfseries}

  # --- CODE BLOCK CONFIGURATION (Simplified) ---
  - \definecolor{shadecolor}{HTML}{F0F0F0}
  - \renewenvironment{Shaded}{\begin{snugshade}}{\end{snugshade}}
  - \fvset{breaklines=true, breakanywhere=true}

  # --- RESPONSE/QUOTE BLOCK CONFIGURATION ---
  - \let\oldquote\quote
  - \let\endoldquote\endquote
  - \renewenvironment{quote}{\begin{tcolorbox}[breakable, colback=white, colframe=mainblue, leftrule=3pt, rightrule=0pt, toprule=0pt, bottomrule=0pt, arc=0pt, sharp corners=all, left=5mm, fontupper=\color{darkgray}, parbox=false]}{\end{tcolorbox}}
---

# Introduction

Ce projet implémente un système de transfert de fichiers distribué robuste, inspiré du protocole FTP. Il repose sur une architecture client-serveur multi-niveaux utilisant des sockets TCP et une gestion fine de la concurrence. L'accent a été mis sur la **résilience** (reprise sur panne) et la **scalabilité** (redirection maître/esclave).

# Architecture Multi-Entités

Le système est décomposé en trois rôles majeurs, permettant de séparer la logique de contrôle du stockage des données.

## Diagramme d'Interconnexion

```text
       [  CLIENT  ] ---- (A) Requête initiale ---> [ SERVEUR MAÎTRE ]
           |                                          |
           |                                          |
           |                                     (B) code 301 (Redirection)
           |                                          |
           | <---------- (C) Redirection -----------  | 
           |
           |
           |---- (D) Nouvelle Connexion ----> [ SERVEUR ESCLAVE ]
                                                  |
                                                  |
                                             (E) Stockage Réel
                                                 (GET/PUT/LS)
```

## Rôles et Responsabilités
- **Client** : Fournit une interface interactive (Shell). Gère la sérialisation des requêtes et la persistance locale pour la reprise sur panne.
- **Serveur Maître** : Agit comme un "Load Balancer" ou point d'entrée unique. Il valide les premières étapes de l'authentification et redirige le client vers un esclave disponible.
- **Serveur Esclave** : Gère l'accès direct au système de fichiers (`serveur_storage/`). Il exécute les commandes lourdes (transferts).

# Cycle de Vie d'une Requête (Diagramme de Séquence)

Voici le flux détaillé pour un téléchargement (`GET`) interrompu puis repris :

```text
Client              Maître              Esclave
  |                   |                   |
  |--- LOGIN -------->|                   |
  |<-- REDIRECTION ---|                   |
  |    (Esclave:2121) |                   |
  |                   |                   |
  |--- LOGIN ---------------------------->|
  |<-- OK --------------------------------|
  |                   |                   |
  |--- GET (file.bin, off:0) ------------>|
  |<-- FILE_DATA (10Mo) ------------------|
  |         X (Crash Réseau)              |
  |                                       |
  |-- (Persistance: saved_offset=10Mo)    |
  |                                       |
  |--- GET (file.bin, off:10Mo) --------->|
  |                                       | (Server does lseek(10Mo))
  |<-- FILE_DATA (Reste...) --------------|
```

# Le Protocole Binaire au Peigne Fin

Pour garantir l'interopérabilité, nous avons banni les structures `printf`/`scanf` au profit d'une sérialisation binaire octet par octet.

## Format de la Requête (`request_t`) - 396 Octets

| Offset | Taille | Champ | Description |
| :--- | :--- | :--- | :--- |
| 0 | 4 | `type` | Type de requête (int, Big-Endian) |
| 4 | 256 | `fichier` | Nom du fichier (char[256]) |
| 260 | 8 | `taille` | Taille du fichier (size_t / uint64) |
| 268 | 64 | `user` | Nom d'utilisateur (char[64]) |
| 332 | 64 | `pass` | Mot de passe (char[64]) |
| 396 | 4 | `offset` | Position de reprise (uint32) |

## Format de la Réponse (`response_t`) - 520 Octets

| Offset | Taille | Champ | Description |
| :--- | :--- | :--- | :--- |
| 0 | 4 | `code` | Code de retour (OK, REDIRECTION, ...) |
| 4 | 8 | `filesize`| Taille des données jointes |
| 12 | 508 | `message` | Message texte ou IP:Port de redirection |

# Concurrence par Pool de Processus (Prefork)

Le serveur utilise un modèle de **Pool de Processus**. Contrairement au modèle `fork-on-demand`, ce modèle crée tous les processus au démarrage.

## Avantages du modèle
1.  **Performance** : Pas de surcharge `fork()` lors de la connexion.
2.  **Robustesse** : Le nombre maximal de clients est limité physiquement, protégeant le serveur contre les attaques de déni de service par saturation de processus.

## Architecture Interne (ASCII Art)

```text
       [  Processus PÈRE (Manager)  ]
              |
              |-- (SIGINT) --> Signal broadcast aux fils
              |-- (Wait)   --> Récolte les fils zombis
              |
      +-------+-------+-------+
      |       |       |       |
    [Fil 1] [Fil 2] [Fil 3] [Fil 4]  <-- Pool de Workers
      |       |       |       |
      +-------+-------+-------+
              |
      [ Kernel Accept Queue ]  <-- Les fils dorment sur accept()
              |
      [  Client entrant...  ]  <-- Le Kernel réveille UN seul fils
```

**Note Technique** : Le partage du `listenfd` entre les fils permet une répartition de charge naturelle gérée par l'ordonnanceur du noyau Linux (prévention du problème du *Thundering Herd* dans les noyaux récents).

# Mécanismes de Robustesse

## Persistance et Reprise (Resume)
Le client maintient un fichier `client_storage/failed_downloads.txt`. Ce fichier est une base de données locale des transferts incomplets.
- **Enregistrement** : Si `rio_readn` retourne une erreur ou 0 prématurément.
- **Reprise** : Avant chaque commande `get`, le client vérifie l'existence d'un état partiel.

## Robust I/O (RIO)
L'utilisation de la bibliothèque **RIO** (inspirée de CS:APP) permet de gérer les **lectures courtes** (short counts) typiques des réseaux lents ou instables. Elle garantit que si l'utilisateur demande $N$ octets, la fonction ne reviendra qu'une fois les $N$ octets lus ou en cas d'erreur réelle.

# Conclusion
Cette architecture modulaire, associée à un protocole binaire strict et un modèle de concurrence performant, offre une solution solide pour le transfert de fichiers en environnement distribué. La gestion de la redirection et de la reprise sur panne élève ce projet au-delà d'un simple client-serveur Echo, vers un véritable système de fichiers réseau.
