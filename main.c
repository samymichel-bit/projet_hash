#include "fonctions.h"
#include <stdint.h>
#include <time.h>

#define FICHIER_ETUDIANTS "etudiants.txt"
#define BENCH_SYNTH_N 5000
#define BENCH_LOOKUPS 50000

static int lire_ligne(char *buf, size_t n)
{
    if (!fgets(buf, (int)n, stdin))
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
        if (end == ligne || *end != '\0' || v < 0.0f || v > 20.0f)
        {
            fprintf(stderr, "Note invalide (attendue entre 0 et 20).\n");
            continue;
        }

        *note = v;
        return 1;
    }
}

static void remplir_dataset_synthetique(etudiant_t *items, size_t n)
{
    const char lettres[] = "abcdefghijklmnopqrstuvwxyz";
    const uint32_t space = 26u * 9u * 9u * 9u * 9u * 9u; /* 1 535 274 combinaisons valides */

    for (size_t i = 0; i < n; i++)
    {
        /* Permutation affine coprime avec space pour garantir n matricules distincts */
        uint32_t code = (uint32_t)((((uint64_t)i * 48611ULL) + 104729ULL) % space);
        memset(&items[i], 0, sizeof(etudiant_t));
        snprintf(items[i].nom, TAILLE_NOM, "Etudiant_%04zu", i);
        items[i].age = 18 + (int)(i % 8);
        items[i].matricule[0] = '2';
        items[i].matricule[1] = '6';
        items[i].matricule[2] = lettres[code % 26u];
        code /= 26u;
        for (int k = 3; k < 8; k++)
        {
            items[i].matricule[k] = (char)('1' + (code % 9u));
            code /= 9u;
        }
        items[i].matricule[8] = '\0';
        items[i].note1 = 12.0f;
        items[i].note2 = 13.5f;
        items[i].note3 = 14.0f;
    }
}

static int executer_stats(void)
{
    hashTable_t table;
    hash_table_init_algo(&table, HASH_FNV1A);
    int charges = hash_table_charger_fichier(&table, FICHIER_ETUDIANTS);
    printf("%d etudiant(s) charge(s) depuis '%s'.\n", charges, FICHIER_ETUDIANTS);
    hash_table_print_stats(&table);
    hash_table_free(&table);
    return charges > 0 ? 0 : 1;
}

static int executer_benchmark(void)
{
    printf("=== Benchmark sur '%s' (table de %d cases) ===\n", FICHIER_ETUDIANTS, TAILLE_TABLE);
    printf("%-12s | %8s | %-10s | %10s | %10s | %9s\n",
           "Algorithme", "Elements", "Cases occ.", "Collisions", "Max chaine", "Chi2");
    printf("-------------+----------+------------+------------+------------+----------\n");

    for (int a = 0; a < HASH_ALGO_COUNT; a++)
    {
        hashTable_t t;
        char occ_buf[16];
        hash_table_init_algo(&t, (hash_algo_t)a);
        hash_table_charger_fichier(&t, FICHIER_ETUDIANTS);
        hash_stats_t s = hash_table_stats(&t);
        snprintf(occ_buf, sizeof(occ_buf), "%zu/%d", s.buckets_used, TAILLE_TABLE);
        printf("%-12s | %8zu | %-10s | %10zu | %10zu | %9.2f\n",
               hash_algo_nom((hash_algo_t)a),
               s.total_elements,
               occ_buf,
               s.collisions,
               s.max_chain_len,
               s.chi_square);
        hash_table_free(&t);
    }

    etudiant_t *items = (etudiant_t *)malloc(BENCH_SYNTH_N * sizeof(etudiant_t));
    if (!items)
    {
        fprintf(stderr, "Erreur allocation memoire benchmark.\n");
        return 1;
    }
    remplir_dataset_synthetique(items, BENCH_SYNTH_N);

    printf("\n=== Benchmark synthetique (%d matricules uniques, %d recherches, %d cases) ===\n",
           BENCH_SYNTH_N, BENCH_LOOKUPS, TAILLE_TABLE);
    printf("%-12s | %8s | %-10s | %10s | %9s | %11s\n",
           "Algorithme", "Inseres", "Cases occ.", "Max chaine", "Chi2", "Temps (ms)");
    printf("-------------+----------+------------+------------+-----------+------------\n");

    volatile size_t found_guard = 0;
    for (int a = 0; a < HASH_ALGO_COUNT; a++)
    {
        hashTable_t t;
        char occ_buf[16];
        hash_table_init_algo(&t, (hash_algo_t)a);

        clock_t t0 = clock();
        for (size_t i = 0; i < BENCH_SYNTH_N; i++)
            hash_table_insert(&t, &items[i]);

        for (size_t k = 0; k < BENCH_LOOKUPS; k++)
        {
            if (hash_table_find(&t, items[k % BENCH_SYNTH_N].matricule) != NULL)
                found_guard++;
        }
        clock_t t1 = clock();

        double elapsed_ms = 1000.0 * (double)(t1 - t0) / (double)CLOCKS_PER_SEC;
        hash_stats_t s = hash_table_stats(&t);
        snprintf(occ_buf, sizeof(occ_buf), "%zu/%d", s.buckets_used, TAILLE_TABLE);
        printf("%-12s | %8zu | %-10s | %10zu | %9.2f | %11.2f\n",
               hash_algo_nom((hash_algo_t)a),
               s.total_elements,
               occ_buf,
               s.max_chain_len,
               s.chi_square,
               elapsed_ms);
        hash_table_free(&t);
    }
    (void)found_guard;
    free(items);
    return 0;
}

static void afficher_aide(const char *prog)
{
    printf("Usage : %s [OPTION]\n", prog);
    printf("Gestionnaire d'etudiants par table de hachage avec chainage.\n\n");
    printf("Options :\n");
    printf("  --stats       Charge '%s' et affiche les statistiques de distribution\n",
           FICHIER_ETUDIANTS);
    printf("  --benchmark   Compare 4 algorithmes de hachage (sum_bytes, djb2, fnv1a, sdbm)\n");
    printf("  --help        Affiche cette aide\n");
}

int main(int argc, char **argv)
{
    if (argc > 1)
    {
        if (strcmp(argv[1], "--stats") == 0)
            return executer_stats();
        if (strcmp(argv[1], "--benchmark") == 0)
            return executer_benchmark();
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)
        {
            afficher_aide(argv[0]);
            return 0;
        }
        fprintf(stderr, "Option inconnue : %s\n", argv[1]);
        afficher_aide(argv[0]);
        return 1;
    }

    hashTable_t table;
    etudiant_t etudiant;
    char matricule[TAILLE_MATRICULE];
    int choix = 0;

    srand((unsigned int)time(NULL));

    hash_table_init(&table);
    int charges = hash_table_charger_fichier(&table, FICHIER_ETUDIANTS);
    printf("%d etudiant(s) charge(s) depuis '%s'.\n", charges, FICHIER_ETUDIANTS);

    do
    {
        printf("\n--------MENU PRINCIPAL-----------\n");
        printf("1. Ajouter un etudiant\n");
        printf("2. Rechercher un etudiant\n");
        printf("3. Supprimer un etudiant\n");
        printf("4. Afficher la table de hachage\n");
        printf("5. Afficher les etudiants (ordre alphabetique par nom)\n");
        printf("6. Afficher les statistiques de distribution\n");
        printf("7. Quitter\n");

        if (!lire_int("\nVotre choix : ", &choix))
            break;

        switch (choix)
        {
        case 1:
            printf("\nNom : ");
            if (!lire_ligne(etudiant.nom, sizeof(etudiant.nom)))
                break;

            if (!lire_int("Age : ", &etudiant.age))
                break;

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
                }
                else
                {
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

                if (hash_table_ajouter_fichier(FICHIER_ETUDIANTS, &etudiant))
                    printf("Etudiant enregistre dans '%s'.\n", FICHIER_ETUDIANTS);
                else
                    fprintf(stderr, "Attention: etudiant ajoute en memoire mais non sauvegarde.\n");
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
                const etudiant_t *res = hash_table_find(&table, matricule);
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
            hash_table_print_stats(&table);
            break;

        case 7:
            printf("\nMerci d'avoir utilise le programme.\n");
            break;

        default:
            printf("\nChoix invalide.\n");
        }

    } while (choix != 7);

    hash_table_free(&table);
    return 0;
}
