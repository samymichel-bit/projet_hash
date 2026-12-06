#include "../fonctions.h"
#include <assert.h>
#include <math.h>

static etudiant_t make_etudiant(const char *nom, const char *mat, float n1, float n2, float n3)
{
    etudiant_t e;
    memset(&e, 0, sizeof(e));
    snprintf(e.nom, TAILLE_NOM, "%s", nom);
    e.age = 20;
    snprintf(e.matricule, TAILLE_MATRICULE, "%s", mat);
    e.note1 = n1;
    e.note2 = n2;
    e.note3 = n3;
    return e;
}

static void test_matricule_validation(void)
{
    assert(matricule_valide("26a12345") == 1);
    assert(matricule_valide("26Z99999") == 1);
    assert(matricule_valide(NULL) == 0);
    assert(matricule_valide("25a12345") == 0);  /* ne commence pas par 26 */
    assert(matricule_valide("26112345") == 0);  /* 3e caractere pas une lettre */
    assert(matricule_valide("26a12340") == 0);  /* chiffre 0 interdit */
    assert(matricule_valide("26a1234") == 0);   /* trop court */
    assert(matricule_valide("26a123456") == 0); /* trop long */
}

static void test_crud_and_chaining_for_all_algos(void)
{
    for (int a = 0; a < HASH_ALGO_COUNT; a++)
    {
        hashTable_t t;
        hash_table_init_algo(&t, (hash_algo_t)a);

        etudiant_t e1 = make_etudiant("Kamga Jean", "26a11111", 12.0f, 14.0f, 16.0f);
        etudiant_t e2 = make_etudiant("Talla Alice", "26b22222", 10.0f, 15.0f, 17.0f);
        etudiant_t e3 = make_etudiant("Njoya Paul", "26c33333", 18.0f, 18.0f, 18.0f);
        etudiant_t dup = make_etudiant("Doublon", "26a11111", 8.0f, 8.0f, 8.0f);
        etudiant_t bad = make_etudiant("Invalide", "99z11111", 8.0f, 8.0f, 8.0f);

        assert(hash_table_insert(&t, &e1) == 1);
        assert(hash_table_insert(&t, &e2) == 1);
        assert(hash_table_insert(&t, &e3) == 1);
        assert(hash_table_insert(&t, &dup) == 0);
        assert(hash_table_insert(&t, &bad) == 0);

        etudiant_t *f1 = hash_table_find(&t, "26a11111");
        assert(f1 != NULL);
        assert(strcmp(f1->nom, "Kamga Jean") == 0);
        assert(fabsf(calculer_moyenne(f1) - 14.0f) < 0.001f);

        assert(hash_table_find(&t, "26z99999") == NULL);

        hash_stats_t s = hash_table_stats(&t);
        assert(s.total_elements == 3);
        assert(s.buckets_used >= 1 && s.buckets_used <= 3);

        assert(hash_table_remove(&t, "26b22222") == 1);
        assert(hash_table_remove(&t, "26b22222") == 0);
        assert(hash_table_find(&t, "26b22222") == NULL);

        assert(hash_table_remove(&t, "26a11111") == 1);
        assert(hash_table_remove(&t, "26c33333") == 1);
        assert(hash_table_stats(&t).total_elements == 0);

        hash_table_free(&t);
    }
}

static void test_load_file_and_collision_removal(void)
{
    hashTable_t t;
    hash_table_init_algo(&t, HASH_FNV1A);

    int loaded = hash_table_charger_fichier(&t, "etudiants.txt");
    assert(loaded == 113);

    hash_stats_t s = hash_table_stats(&t);
    assert(s.total_elements == 113);
    assert(s.buckets_used > 50);
    assert(s.collisions == s.total_elements - s.buckets_used);

    /* Suppression d'un etudiant existant du fichier */
    assert(hash_table_find(&t, "26h43292") != NULL);
    assert(hash_table_remove(&t, "26h43292") == 1);
    assert(hash_table_find(&t, "26h43292") == NULL);
    assert(hash_table_stats(&t).total_elements == 112);

    /* Generation d'un matricule unique */
    char gen[TAILLE_MATRICULE];
    srand(42);
    assert(hash_table_generer_matricule(&t, gen) == 1);
    assert(matricule_valide(gen) == 1);
    assert(hash_table_find(&t, gen) == NULL);

    hash_table_free(&t);
}

int main(void)
{
    test_matricule_validation();
    test_crud_and_chaining_for_all_algos();
    test_load_file_and_collision_removal();
    printf("Tous les tests C11 (+ASan/UBSan) ont reussi.\n");
    return 0;
}
