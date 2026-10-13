#ifndef FONCTIONS_H
#define FONCTIONS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TAILLE_TABLE 100
#define TAILLE_MATRICULE 9   /* format 26LCCCCC : 8 caracteres + '\0' */
#define TAILLE_NOM 50

typedef struct etudiant
{
    int age;
    char matricule[TAILLE_MATRICULE];
    char nom[TAILLE_NOM];
    float note1;   /* note du devoir 1 (sur 20) */
    float note2;   /* note du devoir 2 (sur 20) */
    float note3;   /* note du devoir 3 (sur 20) */
    struct etudiant *suivant;
} etudiant_t;

typedef struct
{
    etudiant_t *table[TAILLE_TABLE];
} hashTable_t;

/* Hash (hache) */
int hash_matricule(const char *matricule);

/* Validation du format 26LCCCCC (L=lettre a-z/A-Z, C=chiffre 1-9) */
int matricule_valide(const char *matricule);

/* Gestion de la table */
void hash_table_init(hashTable_t *table);

/* Renvoie 1 si l'insertion reussit, 0 sinon (matricule invalide/deja pris/erreur memoire) */
int hash_table_insert(hashTable_t *table, const etudiant_t *etudiant);

/* Renvoie le pointeur sur l'etudiant trouve, sinon NULL */
etudiant_t *hash_table_find(hashTable_t *table, const char *matricule);

/* Supprime l'etudiant si trouve, renvoie 1 si succes, 0 sinon */
int hash_table_remove(hashTable_t *table, const char *matricule);

/* Affiche tout (case par case, ordre de hachage) */
void hash_table_print(const hashTable_t *table);

/* Charge les etudiants depuis un fichier texte "nom,age,matricule,note1,note2,note3" */
int hash_table_charger_fichier(hashTable_t *table, const char *nom_fichier);

/* Affiche tous les etudiants tries par ordre alphabetique du nom */
void hash_table_afficher_trie(const hashTable_t *table);

/* Libere toute la memoire allouee par la table */
void hash_table_free(hashTable_t *table);

/* Genere un matricule valide et non deja utilise dans la table (format 26LCCCCC).
   Ecrit le resultat dans matricule_out (buffer d'au moins TAILLE_MATRICULE octets).
   Renvoie 1 si succes, 0 si aucun matricule libre n'a pu etre genere. */
int hash_table_generer_matricule(hashTable_t *table, char *matricule_out);

/* Ajoute une ligne "nom,age,matricule,note1,note2,note3" a la fin du fichier
   texte des etudiants. Renvoie 1 si succes, 0 en cas d'erreur d'ouverture. */
int hash_table_ajouter_fichier(const char *nom_fichier, const etudiant_t *etudiant);

/* Calcule la moyenne des 3 notes d'un etudiant (note1+note2+note3)/3.
   Renvoie 0.0f si etudiant est NULL. */
float calculer_moyenne(const etudiant_t *etudiant);

#endif