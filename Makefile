# Makefile — Projet-Algo
#
# Cibles utiles :
#   make            compile le programme (binaire : main)
#   make run        compile puis lance le programme
#   make clean      supprime les objets et le binaire
#   make distclean  supprime aussi les fichiers generes par les graphes
#
# Variables surchargeables, par exemple :
#   make CFLAGS="-O2 -Wall -Wextra -std=c11"

CC      ?= cc
CFLAGS  ?= -Wall -Wextra -std=c11
LDFLAGS ?=
LDLIBS  ?= -lm

SRCS   := main.c menu.c tui.c ui.c themes.c graph.c etudiant.c liste.c tableau.c arbre.c
OBJS   := $(SRCS:.c=.o)
DEPS   := $(OBJS:.o=.d)

# Sous Windows, le compilateur produit main.exe.
ifeq ($(OS),Windows_NT)
EXEEXT := .exe
else
EXEEXT :=
endif
TARGET := main$(EXEEXT)

# Fichiers produits par l'option "Comparer les approches".
GENERATED := mesures.dat mesures.gp comparaison.png comparaison.svg

.PHONY: all run clean distclean

all: $(TARGET)

# Edition de liens.
$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)

# Compilation avec generation des dependances (-MMD -MP).
%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

distclean: clean
	rm -f $(GENERATED)

# Recompile automatiquement si un en-tete change.
-include $(DEPS)
