# Makefile global du projet DIF CoDec

.PHONY: all lib app clean mrproper help test

all: lib app

# Compilation de la bibliothèque
lib:
	@echo "=== Compilation de libdif ==="
	@$(MAKE) -C libdif

# Compilation de l'application
app: lib
	@echo "=== Compilation de l'application ==="
	@$(MAKE) -C app

# Nettoyage
clean:
	@echo "=== Nettoyage ==="
	@$(MAKE) -C libdif clean
	@$(MAKE) -C app clean

# Nettoyage complet
mrproper:
	@echo "=== Nettoyage complet ==="
	@$(MAKE) -C libdif mrproper
	@$(MAKE) -C app mrproper

# Aide
help:
	@echo "Projet DIF CoDec - Encodeur/Décodeur différentiel"
	@echo ""
	@echo "Commandes disponibles:"
	@echo "  make          - Compile la bibliothèque et l'application"
	@echo "  make lib      - Compile uniquement la bibliothèque"
	@echo "  make app      - Compile uniquement l'application"
	@echo "  make clean    - Supprime les fichiers objets et exécutables"
	@echo "  make mrproper - Nettoyage complet"
	@echo "  make help     - Affiche cette aide"
	@echo ""
	@echo "Utilisation de l'application:"
	@echo "  cd app && LD_LIBRARY_PATH=../libdif ./difcodec -h"
