# --- Configuration du Compilateur ---
CC       := gcc
CFLAGS   := -Wall -Wextra -Werror -Isrc/lib -Isrc/client/include -Isrc/server/include -MMD
LDFLAGS  := -lpthread

# --- Dossiers ---
SRC_DIR  := src
LIB_DIR  := $(SRC_DIR)/lib
CLT_DIR  := $(SRC_DIR)/client/src
SRV_DIR  := $(SRC_DIR)/server/src
OBJ_DIR  := obj

# Sources & Objets
SRC_LIB  := $(wildcard $(LIB_DIR)/*.c)
SRC_CLT  := $(wildcard $(CLT_DIR)/*.c)
SRC_SRV  := $(wildcard $(SRV_DIR)/*.c)
SRC_TST  := src/client/test/test_client.c
# SRC_REQ  := $(CLT_DIR)/requete.c

# Transformation des chemins source en chemins objets
OBJ_LIB  := $(SRC_LIB:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
OBJ_CLT  := $(SRC_CLT:$(CLT_DIR)/%.c=$(OBJ_DIR)/client/%.o)
OBJ_SRV  := $(SRC_SRV:$(SRV_DIR)/%.c=$(OBJ_DIR)/server/%.o)
# OBJ_REQ  := $(OBJ_DIR)/client/requete.o

# --- Exécutables ---
CLIENT   := client
SERVEUR  := server
TEST_CLT := test_client
PROGS    := $(CLIENT) $(SERVEUR)

# --- Couleurs pour les messages ---
RESET   := \033[0m
RED     := \033[31m
GREEN   := \033[32m
YELLOW  := \033[33m
BLUE    := \033[34m
CYAN    := \033[36m

# --- Règles Principales ---
.PHONY: all clean disclean format debug asan setup help doc client_test

all: setup $(PROGS)

setup:
	@mkdir -p $(OBJ_DIR)/lib $(OBJ_DIR)/client $(OBJ_DIR)/server
	@git config --local core.hooksPath .hooks 2>/dev/null || true

# --- Liens (Link) ---
$(CLIENT): $(OBJ_CLT) $(OBJ_LIB)
	@printf "$(BLUE)[LINK]$(RESET) Création de l'exécutable client...\n"
	@$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@printf "$(GREEN)[OK]$(RESET) Client prêt.\n"

$(SERVEUR): $(OBJ_SRV) $(OBJ_LIB) #$(OBJ_REQ)
	@printf "$(BLUE)[LINK]$(RESET) Création de l'exécutable serveur...\n"
	@$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@printf "$(GREEN)[OK]$(RESET) Serveur prêt.\n"

client_test: setup $(OBJ_LIB) $(OBJ_DIR)/client/requete.o $(OBJ_DIR)/client/gestion_pane.o $(OBJ_DIR)/client/client_core.o
	@printf "$(BLUE)[TEST]$(RESET) Compilation des tests client...\n"
	@$(CC) $(CFLAGS) $(SRC_TST) $(OBJ_LIB) $(OBJ_DIR)/client/requete.o $(OBJ_DIR)/client/gestion_pane.o $(OBJ_DIR)/client/client_core.o -o $(TEST_CLT) $(LDFLAGS)
	@printf "$(GREEN)[RUN]$(RESET) Exécution des tests...\n"
	@./$(TEST_CLT)
	@rm -f $(TEST_CLT)

# Compilation des objets lib
$(OBJ_DIR)/lib/%.o: $(LIB_DIR)/%.c
	@printf "$(YELLOW)[CC]$(RESET) Compilation de $<...\n"
	@$(CC) $(CFLAGS) -c $< -o $@

# Compilation des objets client
$(OBJ_DIR)/client/%.o: $(CLT_DIR)/%.c
	@printf "$(YELLOW)[CC]$(RESET) Compilation de $<...\n"
	@$(CC) $(CFLAGS) -c $< -o $@

# Compilation des objets serveur
$(OBJ_DIR)/server/%.o: $(SRV_DIR)/%.c
	@printf "$(YELLOW)[CC]$(RESET) Compilation de $<...\n"
	@$(CC) $(CFLAGS) -c $< -o $@


# Inclusion des fichiers de dépendances (.d) générés par -MMD
-include $(OBJ_LIB:.o=.d) $(OBJ_CLT:.o=.d) $(OBJ_SRV:.o=.d)

# --- Options de Build ---
debug: CFLAGS += -g -DDEBUG
debug: all

asan: CFLAGS += -g -fsanitize=address -fsanitize=undefined
asan: LDFLAGS += -fsanitize=address -fsanitize=undefined
asan: all

# --- Outils & Maintenance ---
clean:
	@printf "$(RED)[CLEAN]$(RESET) Suppression des objets et exécutables...\n"
	@rm -rf $(OBJ_DIR) $(PROGS)
	@printf "$(GREEN)[OK]$(RESET) Nettoyage terminé.\n"

disclean:
	@printf "$(RED)[CLEAN]$(RESET) Suppression complète (objets, exécutables, logs)...\n"
	@rm -rf $(OBJ_DIR) $(PROGS) *.log
	@printf "$(GREEN)[OK]$(RESET) Nettoyage complet terminé.\n"

format:
	@printf "$(CYAN)[FORMAT]$(RESET) Nettoyage et reformatage du code source...\n"
	@find $(SRC_DIR) -type f \( -name "*.c" -o -name "*.h" \) -exec clang-format -i {} +
	@printf "$(GREEN)[OK]$(RESET) Tous les fichiers ont été formatés selon le style défini (.clang-format).\n"

doc: MODEL_CR.md
	@printf "$(CYAN)[DOC]$(RESET) Génération du PDF avec pandoc...\n"
	@pandoc --highlight-style=tango MODEL_CR.md -o Compte_Rendu.pdf --pdf-engine=xelatex 2>/dev/null || \
	 echo "Erreur: pandoc ou xelatex non trouvé. Vérifiez votre installation."

help:
	@echo "Usage: make [target]"
	@echo ""
	@echo "Targets:"
	@echo "  all     : Compile le client et le serveur (défaut)"
	@echo "  debug   : Compile avec les symboles de debug"
	@echo "  asan    : Compile avec AddressSanitizer"
	@echo "  clean   : Supprime les fichiers compilés"
	@echo "  disclean: Supprime tous les fichiers compilés et les logs"
	@echo "  format  : Formate le code source"
	@echo "  doc     : Génère le compte-rendu PDF"
	@echo "  help    : Affiche ce message"
