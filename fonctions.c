#include "fonctions.h"
#include <math.h>
#include <stdint.h>

static uint32_t hash_sum_bytes(const char *s)
{
    uint32_t somme = 0;
    for (size_t i = 0; s[i] != '\0'; i++)
        somme += (unsigned char)s[i];
    return somme;
}

static uint32_t hash_djb2(const char *s)
{
    uint32_t h = 5381u;
    for (size_t i = 0; s[i] != '\0'; i++)
        h = ((h << 5) + h) + (unsigned char)s[i];
    return h;
}

static uint32_t hash_fnv1a(const char *s)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; s[i] != '\0'; i++)
    {
        h ^= (unsigned char)s[i];
        h *= 16777619u;
    }
    return h;
}

static uint32_t hash_sdbm(const char *s)
{
    uint32_t h = 0;
    for (size_t i = 0; s[i] != '\0'; i++)
        h = (unsigned char)s[i] + (h << 6) + (h << 16) - h;
    return h;
}

const char *hash_algo_nom(hash_algo_t algo)
{
    switch (algo)
    {
    case HASH_SUM_BYTES:
        return "sum_bytes";
    case HASH_DJB2:
        return "djb2";
    case HASH_FNV1A:
        return "fnv1a";
    case HASH_SDBM:
        return "sdbm";
    default:
        return "inconnu";
    }
}

int hash_matricule_algo(const char *matricule, hash_algo_t algo)
{
    if (!matricule)
        return 0;

    uint32_t raw = 0;
    switch (algo)
    {
    case HASH_DJB2:
        raw = hash_djb2(matricule);
        break;
    case HASH_FNV1A:
        raw = hash_fnv1a(matricule);
        break;
    case HASH_SDBM:
        raw = hash_sdbm(matricule);
        break;
    case HASH_SUM_BYTES:
    default:
        raw = hash_sum_bytes(matricule);
        break;
    }
    return (int)(raw % TAILLE_TABLE);
}

int hash_matricule(const char *matricule)
{
    return hash_matricule_algo(matricule, HASH_SUM_BYTES);
}

/* Verifie le format 26LCCCCC : "2","6", 1 lettre, puis 5 chiffres non nuls */
int matricule_valide(const char *matricule)
{
    if (!matricule)
        return 0;
    if (strlen(matricule) != TAILLE_MATRICULE - 1)
        return 0;
    if (matricule[0] != '2' || matricule[1] != '6')
        return 0;
    if (!isalpha((unsigned char)matricule[2]))
        return 0;
    for (int i = 3; i < 8; i++)
    {
        if (!isdigit((unsigned char)matricule[i]) || matricule[i] == '0')
            return 0;
    }
    return 1;
}

void hash_table_init_algo(hashTable_t *table, hash_algo_t algo)
{
    if (!table)
        return;

    for (int i = 0; i < TAILLE_TABLE; i++)
        table->table[i] = NULL;
    table->algo = (algo >= 0 && algo < HASH_ALGO_COUNT) ? algo : HASH_SUM_BYTES;
}

void hash_table_init(hashTable_t *table)
{
    hash_table_init_algo(table, HASH_FNV1A);
}

int hash_table_insert(hashTable_t *table, const etudiant_t *etudiant)
{
    if (!table || !etudiant)
    {
        fprintf(stderr, "Erreur: parametre NULL passe a l'insertion.\n");
        return 0;
    }

    if (!matricule_valide(etudiant->matricule))
    {
        fprintf(stderr, "Erreur: matricule invalide '%s' (format attendu 26LCCCCC).\n",
                etudiant->matricule);
        return 0;
    }

    if (hash_table_find(table, etudiant->matricule) != NULL)
    {
        fprintf(stderr, "Erreur: le matricule '%s' existe deja.\n", etudiant->matricule);
        return 0;
    }

    int index = hash_matricule_algo(etudiant->matricule, table->algo);

    etudiant_t *nouveau = (etudiant_t *)malloc(sizeof(etudiant_t));
    if (!nouveau)
    {
        fprintf(stderr, "Erreur: allocation memoire echouee.\n");
        return 0;
    }

    *nouveau = *etudiant;
    nouveau->suivant = table->table[index];
    table->table[index] = nouveau;
    return 1;
}

etudiant_t *hash_table_find(const hashTable_t *table, const char *matricule)
{
    if (!table || !matricule)
        return NULL;

    int index = hash_matricule_algo(matricule, table->algo);

    etudiant_t *courant = table->table[index];
    while (courant)
    {
        if (strcmp(courant->matricule, matricule) == 0)
            return courant;
        courant = courant->suivant;
    }

    return NULL;
}

int hash_table_remove(hashTable_t *table, const char *matricule)
{
    if (!table || !matricule)
        return 0;

    int index = hash_matricule_algo(matricule, table->algo);

    etudiant_t *courant = table->table[index];
    etudiant_t *precedent = NULL;

    while (courant)
    {
        if (strcmp(courant->matricule, matricule) == 0)
        {
            if (!precedent)
                table->table[index] = courant->suivant;
            else
                precedent->suivant = courant->suivant;

            free(courant);
            return 1;
        }

        precedent = courant;
        courant = courant->suivant;
    }

    return 0;
}

hash_stats_t hash_table_stats(const hashTable_t *table)
{
    hash_stats_t s;
    memset(&s, 0, sizeof(s));
    if (!table)
        return s;

    size_t counts[TAILLE_TABLE];
    for (int i = 0; i < TAILLE_TABLE; i++)
    {
        size_t len = 0;
        for (const etudiant_t *c = table->table[i]; c != NULL; c = c->suivant)
            len++;
        counts[i] = len;
        s.total_elements += len;
        if (len > 0)
            s.buckets_used++;
        if (len > s.max_chain_len)
            s.max_chain_len = len;
    }

    if (s.total_elements > s.buckets_used)
        s.collisions = s.total_elements - s.buckets_used;

    s.load_factor = (double)s.total_elements / (double)TAILLE_TABLE;
    s.avg_chain_non_empty = s.buckets_used > 0 ? (double)s.total_elements / (double)s.buckets_used : 0.0;

    if (s.total_elements > 0)
    {
        double expected = s.load_factor;
        double var_sum = 0.0;
        double chi2 = 0.0;
        for (int i = 0; i < TAILLE_TABLE; i++)
        {
            double diff = (double)counts[i] - expected;
            var_sum += diff * diff;
            if (expected > 0.0)
                chi2 += (diff * diff) / expected;
        }
        s.stddev_chain = sqrt(var_sum / (double)TAILLE_TABLE);
        s.chi_square = chi2;
    }

    return s;
}

void hash_table_print_stats(const hashTable_t *table)
{
    if (!table)
        return;

    hash_stats_t s = hash_table_stats(table);
    printf("\n===== STATISTIQUES DE LA TABLE (%s) =====\n", hash_algo_nom(table->algo));
    printf("Elements totaux       : %zu\n", s.total_elements);
    printf("Cases utilisees       : %zu / %d (%.1f%%)\n",
           s.buckets_used, TAILLE_TABLE, 100.0 * (double)s.buckets_used / (double)TAILLE_TABLE);
    printf("Collisions            : %zu\n", s.collisions);
    printf("Facteur de charge     : %.2f\n", s.load_factor);
    printf("Longueur max chaine   : %zu\n", s.max_chain_len);
    printf("Moyenne (cases occ.)  : %.2f\n", s.avg_chain_non_empty);
    printf("Ecart-type distribution : %.2f (chi2 = %.2f)\n", s.stddev_chain, s.chi_square);
}

void hash_table_print(const hashTable_t *table)
{
    if (!table)
        return;

    printf("\n========== TABLE DE HACHAGE (%s) ==========\n", hash_algo_nom(table->algo));

    for (int i = 0; i < TAILLE_TABLE; i++)
    {
        if (!table->table[i])
            continue;

        printf("[%d] -> ", i);

        const etudiant_t *courant = table->table[i];
        while (courant)
        {
            printf("{Nom:%s | Age:%d | Mat:%s | N1:%.2f N2:%.2f N3:%.2f | Moy:%.2f} -> ",
                   courant->nom,
                   courant->age,
                   courant->matricule,
                   courant->note1,
                   courant->note2,
                   courant->note3,
                   calculer_moyenne(courant));
            courant = courant->suivant;
        }

        printf("NULL\n");
    }
}

int hash_table_charger_fichier(hashTable_t *table, const char *nom_fichier)
{
    if (!table || !nom_fichier)
        return 0;

    FILE *f = fopen(nom_fichier, "r");
    if (!f)
    {
        fprintf(stderr, "Erreur: impossible d'ouvrir le fichier '%s'.\n", nom_fichier);
        return 0;
    }

    char ligne[256];
    int numero_ligne = 0;
    int nb_charges = 0;

    while (fgets(ligne, sizeof(ligne), f))
    {
        numero_ligne++;
        ligne[strcspn(ligne, "\r\n")] = '\0';

        if (strlen(ligne) == 0)
            continue;

        char *champ_nom = strtok(ligne, ",");
        char *champ_age = strtok(NULL, ",");
        char *champ_mat = strtok(NULL, ",");
        char *champ_n1 = strtok(NULL, ",");
        char *champ_n2 = strtok(NULL, ",");
        char *champ_n3 = strtok(NULL, ",");

        if (!champ_nom || !champ_age || !champ_mat)
        {
            fprintf(stderr, "Attention: ligne %d mal formee, ignoree.\n", numero_ligne);
            continue;
        }

        etudiant_t e;
        memset(&e, 0, sizeof(e));
        strncpy(e.nom, champ_nom, TAILLE_NOM - 1);
        e.age = atoi(champ_age);
        strncpy(e.matricule, champ_mat, TAILLE_MATRICULE - 1);
        e.note1 = champ_n1 ? (float)atof(champ_n1) : 0.0f;
        e.note2 = champ_n2 ? (float)atof(champ_n2) : 0.0f;
        e.note3 = champ_n3 ? (float)atof(champ_n3) : 0.0f;
        e.suivant = NULL;

        if (!matricule_valide(e.matricule))
        {
            fprintf(stderr, "Attention: ligne %d, matricule invalide '%s', ignoree.\n",
                    numero_ligne, e.matricule);
            continue;
        }

        if (hash_table_insert(table, &e))
            nb_charges++;
    }

    fclose(f);
    return nb_charges;
}

static int comparer_par_nom(const void *a, const void *b)
{
    const etudiant_t *ea = *(const etudiant_t *const *)a;
    const etudiant_t *eb = *(const etudiant_t *const *)b;
    return strcmp(ea->nom, eb->nom);
}

void hash_table_afficher_trie(const hashTable_t *table)
{
    if (!table)
        return;

    size_t total = 0;
    for (int i = 0; i < TAILLE_TABLE; i++)
        for (const etudiant_t *c = table->table[i]; c != NULL; c = c->suivant)
            total++;

    if (total == 0)
    {
        printf("\nAucun etudiant dans la table.\n");
        return;
    }

    etudiant_t **liste = (etudiant_t **)malloc(total * sizeof(etudiant_t *));
    if (!liste)
    {
        fprintf(stderr, "Erreur: allocation memoire echouee pour le tri.\n");
        return;
    }

    size_t n = 0;
    for (int i = 0; i < TAILLE_TABLE; i++)
        for (etudiant_t *c = table->table[i]; c != NULL; c = c->suivant)
            liste[n++] = c;

    qsort(liste, n, sizeof(etudiant_t *), comparer_par_nom);

    printf("\n===== ETUDIANTS (ordre alphabetique par nom) =====\n");
    printf("%-25s | %4s | %-9s | %6s %6s %6s | %6s\n",
           "Nom", "Age", "Matricule", "N1", "N2", "N3", "Moyenne");
    for (size_t i = 0; i < n; i++)
        printf("%-25s | %2d ans | %s | %6.2f %6.2f %6.2f | %6.2f\n",
               liste[i]->nom,
               liste[i]->age,
               liste[i]->matricule,
               liste[i]->note1,
               liste[i]->note2,
               liste[i]->note3,
               calculer_moyenne(liste[i]));

    free(liste);
}

void hash_table_free(hashTable_t *table)
{
    if (!table)
        return;

    for (int i = 0; i < TAILLE_TABLE; i++)
    {
        etudiant_t *courant = table->table[i];
        while (courant)
        {
            etudiant_t *suivant = courant->suivant;
            free(courant);
            courant = suivant;
        }
        table->table[i] = NULL;
    }
}

int hash_table_generer_matricule(const hashTable_t *table, char *matricule_out)
{
    if (!table || !matricule_out)
        return 0;

    const char lettres[] = "abcdefghijklmnopqrstuvwxyz";
    const int max_tentatives = 10000;

    for (int tentative = 0; tentative < max_tentatives; tentative++)
    {
        char candidat[TAILLE_MATRICULE];
        candidat[0] = '2';
        candidat[1] = '6';
        candidat[2] = lettres[rand() % 26];
        for (int i = 3; i < 8; i++)
            candidat[i] = (char)('1' + (rand() % 9));
        candidat[8] = '\0';

        if (matricule_valide(candidat) && hash_table_find(table, candidat) == NULL)
        {
            strncpy(matricule_out, candidat, TAILLE_MATRICULE - 1);
            matricule_out[TAILLE_MATRICULE - 1] = '\0';
            return 1;
        }
    }

    fprintf(stderr, "Erreur: impossible de generer un matricule libre apres %d tentatives.\n",
            max_tentatives);
    return 0;
}

int hash_table_ajouter_fichier(const char *nom_fichier, const etudiant_t *etudiant)
{
    if (!nom_fichier || !etudiant)
        return 0;

    FILE *f = fopen(nom_fichier, "a");
    if (!f)
    {
        fprintf(stderr, "Erreur: impossible d'ouvrir '%s' en ecriture.\n", nom_fichier);
        return 0;
    }

    fprintf(f, "%s,%d,%s,%.2f,%.2f,%.2f\n",
            etudiant->nom, etudiant->age, etudiant->matricule,
            etudiant->note1, etudiant->note2, etudiant->note3);
    fclose(f);
    return 1;
}

float calculer_moyenne(const etudiant_t *etudiant)
{
    if (!etudiant)
        return 0.0f;
    return (etudiant->note1 + etudiant->note2 + etudiant->note3) / 3.0f;
}
