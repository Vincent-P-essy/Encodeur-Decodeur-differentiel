# Makefile pour la bibliothèque libdif

CC = gcc
CFLAGS = -Wall -Wextra -O2 -fPIC -Iinclude
LDFLAGS = -shared

# Répertoires
SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj

# Fichiers
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
TARGET = libdif.so

# Règle par défaut
all: $(TARGET)

# Création de la bibliothèque partagée
$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^
	@echo "Bibliothèque $(TARGET) créée avec succès"

# Compilation des fichiers objets
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Création du répertoire obj
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Nettoyage
clean:
	rm -rf $(OBJ_DIR) $(TARGET)
	@echo "Nettoyage effectué"

# Nettoyage complet
mrproper: clean
	rm -f *~ $(SRC_DIR)/*~ $(INC_DIR)/*~

# Aide
help:
	@echo "Makefile pour libdif"
	@echo "Commandes disponibles:"
	@echo "  make          - Compile la bibliothèque"
	@echo "  make clean    - Supprime les fichiers objets et la bibliothèque"
	@echo "  make mrproper - Nettoyage complet"
	@echo "  make help     - Affiche cette aide"

.PHONY: all clean mrproper help
