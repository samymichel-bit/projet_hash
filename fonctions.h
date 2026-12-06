#ifndef FONCTIONS_H
#define FONCTIONS_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAILLE_TABLE 100
#define TAILLE_MATRICULE 9 /* format 26LCCCCC : 8 caracteres + '\0' */
#define TAILLE_NOM 50

typedef enum
{
    HASH_SUM_BYTES = 0,
    HASH_DJB2 = 1,
    HASH_FNV1A = 2,
    HASH_SDBM = 3,
    HASH_ALGO_COUNT = 4
} hash_algo_t;

typedef struct etudiant
{
    int age;
    char matricule[TAILLE_MATRICULE];
    char nom[TAILLE_NOM];
    float note1; /* note du devoir 1 (sur 20) */
    float note2; /* note du devoir 2 (sur 20) */
    float note3; /* note du devoir 3 (sur 20) */
    struct etudiant *suivant;
} etudiant_t;

typedef struct
{
    etudiant_t *table[TAILLE_TABLE];
    hash_algo_t algo;
} hashTable_t;

typedef struct
{
    size_t total_elements;
    size_t buckets_used;
    size_t collisions;
    size_t max_chain_len;
    double load_factor;
    double avg_chain_non_empty;
    double stddev_chain;
    double chi_square;
} hash_stats_t;

/* Retourne le nom lisible d'un algorithme de hachage */
const char *hash_algo_nom(hash_algo_t algo);

/* Calcule l'indice de hachage selon l'algorithme specifie */
int hash_matricule_algo(const char *matricule, hash_algo_t algo);

/* Hash par defaut (retrocompatible) */
int hash_matricule(const char *matricule);

/* Validation du format 26LCCCCC (L=lettre a-z/A-Z, C=chiffre 1-9) */
int matricule_valide(const char *matricule);

/* Gestion de la table */
void hash_table_init(hashTable_t *table);
void hash_table_init_algo(hashTable_t *table, hash_algo_t algo);

/* Renvoie 1 si l'insertion reussit, 0 sinon (matricule invalide/deja pris/erreur memoire) */
int hash_table_insert(hashTable_t *table, const etudiant_t *etudiant);

/* Renvoie le pointeur sur l'etudiant trouve, sinon NULL */
etudiant_t *hash_table_find(const hashTable_t *table, const char *matricule);

/* Supprime l'etudiant si trouve, renvoie 1 si succes, 0 sinon */
int hash_table_remove(hashTable_t *table, const char *matricule);

/* Calcule et affiche les statistiques de distribution de la table */
hash_stats_t hash_table_stats(const hashTable_t *table);
void hash_table_print_stats(const hashTable_t *table);

/* Affiche tout (case par case, ordre de hachage) */
void hash_table_print(const hashTable_t *table);

/* Charge les etudiants depuis un fichier texte "nom,age,matricule,note1,note2,note3" */
int hash_table_charger_fichier(hashTable_t *table, const char *nom_fichier);

/* Affiche tous les etudiants tries par ordre alphabetique du nom */
void hash_table_afficher_trie(const hashTable_t *table);

/* Libere toute la memoire allouee par la table */
void hash_table_free(hashTable_t *table);

/* Genere un matricule valide et non deja utilise dans la table (format 26LCCCCC). */
int hash_table_generer_matricule(const hashTable_t *table, char *matricule_out);

/* Ajoute une ligne "nom,age,matricule,note1,note2,note3" a la fin du fichier. */
int hash_table_ajouter_fichier(const char *nom_fichier, const etudiant_t *etudiant);

/* Calcule la moyenne des 3 notes d'un etudiant (note1+note2+note3)/3. */
float calculer_moyenne(const etudiant_t *etudiant);

#endif
