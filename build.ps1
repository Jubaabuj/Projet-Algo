# Compile l'application avec son icone, puis la lance si tout s'est bien passe
windres icon.rc -O coff -o icon.o
if ($?) {
    gcc gui.c etudiant.c liste.c tableau.c arbre.c icon.o -o gui.exe -lraylib -lopengl32 -lgdi32 -lwinmm
}
if ($?) { .\gui.exe }
