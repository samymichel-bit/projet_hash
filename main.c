#include "fonctions.h"
#include <time.h>

#define FICHIER_ETUDIANTS "etudiants.txt"

/* Lecture robuste d'une ligne puis conversion */
static int lire_ligne(char *buf, size_t n)
{
    if (!fgets(buf, n, stdin))
        return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

static int lire_int(const char *libelle, int *out)
{
    char ligne[64];

    for (;;)
    {
        printf("%s", libelle);
        if (!lire_ligne(ligne, sizeof(ligne)))
            return 0;

        char *end = NULL;
        long v = strtol(ligne, &end, 10);
        if (end == ligne || *end != '\0')
        {
            fprintf(stderr, "Entree invalide.\n");
            continue;
        }

        *out = (int)v;
        return 1;
    }
}

static int saisir_note(const char *libelle, float *note)
{
    char ligne[64];

    for (;;)
    {
        printf("%s (0 a 20) : ", libelle);
        if (!lire_ligne(ligne, sizeof(ligne)))
            return 0;

        char *end = NULL;
        float v = strtof(ligne, &end);
        if (end == ligne || *end != '\0')
        {
            fprintf(stderr, "Note invalide.\n");
            continue;
        }

        *note = v;
        return 1;
    }
}

int main(void)
{
    hashTable_t table;
    etudiant_t etudiant;

    char matricule[TAILLE_MATRICULE];
    int choix;

    srand((unsigned int)time(NULL));

    hash_table_init(&table);

    /* Chargement automatique des etudiants pre-remplis au demarrage */
    hash_table_charger_fichier(&table, FICHIER_ETUDIANTS);

    do
    {
        printf("\n--------MENU PRINCIPAL-----------\n");
        printf("1. Ajouter un etudiant\n");
        printf("2. Rechercher un etudiant\n");
        printf("3. Supprimer un etudiant\n");
        printf("4. Afficher la table de hachage\n");
        printf("5. Afficher les etudiants (ordre alphabetique par nom)\n");
        printf("6. Quitter\n");

        if (!lire_int("\nVotre choix : ", &choix))
            break;

        switch (choix)
        {
        case 1:
            printf("\nNom : ");
            if (!fgets(etudiant.nom, TAILLE_NOM, stdin))
                return 1;
            etudiant.nom[strcspn(etudiant.nom, "\r\n")] = '\0';

            if (!lire_int("Age : ", &etudiant.age))
                break;

            /* Saisie des 3 notes de l'etudiant */
            if (!saisir_note("Note 1", &etudiant.note1))

                break;
            if (!saisir_note("Note 2", &etudiant.note2))
                break;
            if (!saisir_note("Note 3", &etudiant.note3))
                break;

            printf("Avez-vous deja un matricule ? (o/N) : ");
            {
                char reponse[16];
                if (!lire_ligne(reponse, sizeof(reponse)))
                    break;

                if (reponse[0] == 'o' || reponse[0] == 'O')
                {
                    printf("Matricule (format 26LCCCCC) : ");
                    if (!lire_ligne(etudiant.matricule, sizeof(etudiant.matricule)))
                        break;

                    /* Nettoie espaces eventuels */
                    reponse[0] = '\0';
                }
                else
                {
                    /* Pas de matricule fourni : on en genere un automatiquement */
                    if (!hash_table_generer_matricule(&table, etudiant.matricule))
                    {
                        fprintf(stderr, "\nEchec de la generation automatique du matricule.\n");
                        break;
                    }
                    printf("Matricule genere automatiquement : %s\n", etudiant.matricule);
                }
            }

            etudiant.suivant = NULL;
            if (hash_table_insert(&table, &etudiant))
            {
                printf("\nEtudiant ajoute avec succes. Moyenne : %.2f\n",
                       calculer_moyenne(&etudiant));

                /* Sauvegarde immediate dans le fichier texte pour persister l'ajout */
                if (hash_table_ajouter_fichier(FICHIER_ETUDIANTS, &etudiant))
                    printf("Etudiant enregistre dans '%s'.\n", FICHIER_ETUDIANTS);
                else
                    fprintf(stderr, "Attention: etudiant ajoute en memoire mais non sauvegarde dans le fichier.\n");
            }
            else
            {
                printf("\nEchec de l'ajout (voir message d'erreur ci-dessus).\n");
            }
            break;

        case 2:
            printf("\nEntrer le matricule a rechercher : ");
            if (!lire_ligne(matricule, sizeof(matricule)))
                break;

            {
                etudiant_t *res = hash_table_find(&table, matricule);
                if (res)
                {
                    printf("\n===== Etudiant trouve =====\n");
                    printf("Nom        : %s\n", res->nom);
                    printf("Age        : %d\n", res->age);
                    printf("Matricule  : %s\n", res->matricule);
                    printf("Note 1     : %.2f\n", res->note1);
                    printf("Note 2     : %.2f\n", res->note2);
                    printf("Note 3     : %.2f\n", res->note3);
                    printf("Moyenne    : %.2f\n", calculer_moyenne(res));
                }
                else
                {
                    printf("\nAucun etudiant trouve.\n");
                }
            }
            break;

        case 3:
            printf("\nEntrer le matricule a supprimer : ");
            if (!lire_ligne(matricule, sizeof(matricule)))
                break;

            if (hash_table_remove(&table, matricule))
                printf("Etudiant supprime avec succes.\n");
            else
                printf("Etudiant introuvable.\n");
            break;

        case 4:
            hash_table_print(&table);
            break;

        case 5:
            hash_table_afficher_trie(&table);
            break;

        case 6:
            printf("\nMerci d'avoir utilise le programme.\n");
            break;

        default:
            printf("\nChoix invalide.\n");
        }

    } while (choix != 6);

    hash_table_free(&table);
    return 0;
}

