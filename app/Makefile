# Makefile pour l'application difcodec

CC = gcc
CFLAGS = -Wall -Wextra -O2 -I../libdif/include
LDFLAGS = -L../libdif -ldif

# Répertoires
SRC_DIR = src
OBJ_DIR = obj

# Fichiers
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
TARGET = difcodec

# Règle par défaut
all: $(TARGET)

# Création de l'exécutable
$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ $(LDFLAGS)
	@echo "Programme $(TARGET) créé avec succès"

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
	rm -f *~ $(SRC_DIR)/*~

# Aide
help:
	@echo "Makefile pour l'application difcodec"
	@echo "Commandes disponibles:"
	@echo "  make          - Compile l'application"
	@echo "  make clean    - Supprime les fichiers objets et l'exécutable"
	@echo "  make mrproper - Nettoyage complet"
	@echo "  make help     - Affiche cette aide"

.PHONY: all clean mrproper help
