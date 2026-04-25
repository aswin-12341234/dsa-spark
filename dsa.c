#include <stdio.h>
#include <string.h>
#include <stdlib.h>


#define MAX_LINES    10
#define MAX_WORDS   100
#define MAX_NNZ     500
#define MAX_LINE_LEN 200
#define MAX_WORD_LEN  20


typedef struct {
    char vocab[MAX_WORDS][MAX_WORD_LEN];
    int  size;
} Vocabulary;

typedef struct {
    int values [MAX_NNZ];
    int col_idx[MAX_NNZ];
    int row_ptr[MAX_LINES + 1];
    int nnz;        
} CSRMatrix;


static const char *corpus[MAX_LINES] = {
    "data structures are fun and data is powerful",
    "algorithms and data structures are important",
    "learning data structures takes time and practice",
    "practice makes concepts in data structures strong",
    "algorithms solve problems and data helps",
    "understanding structures and algorithms is useful",
    "data data data makes patterns visible",
    "practice and patience improve problem solving",
    "structures help organize data efficiently",
    "algorithms and structures go hand in hand"
};


static int vocab_find(const Vocabulary *v, const char *word)
{
    for (int i = 0; i < v->size; i++)
        if (strcmp(v->vocab[i], word) == 0) return i;
    return -1;
}

static int vocab_add(Vocabulary *v, const char *word)
{
    int idx = vocab_find(v, word);
    if (idx >= 0) return idx;

    if (v->size >= MAX_WORDS) {
        fprintf(stderr, "Error: vocabulary limit (%d) exceeded\n", MAX_WORDS);
        exit(EXIT_FAILURE);
    }
    strncpy(v->vocab[v->size], word, MAX_WORD_LEN - 1);
    v->vocab[v->size][MAX_WORD_LEN - 1] = '\0';
    return v->size++;
}


static void csr_build(CSRMatrix *mat, Vocabulary *vocab,
                      const char **lines, int num_lines)
{
    mat->nnz      = 0;
    mat->num_rows = num_lines;
    char buf[MAX_LINE_LEN];

    for (int row = 0; row < num_lines; row++) {
        mat->row_ptr[row] = mat->nnz;

        strncpy(buf, lines[row], MAX_LINE_LEN - 1);
        buf[MAX_LINE_LEN - 1] = '\0';

        for (char *tok = strtok(buf, " "); tok; tok = strtok(NULL, " ")) {
            int col = vocab_add(vocab, tok);

         
            int updated = 0;
            for (int k = mat->row_ptr[row]; k < mat->nnz; k++) {
                if (mat->col_idx[k] == col) {
                    mat->values[k]++;
                    updated = 1;
                    break;
                }
            }

            if (!updated) {
                if (mat->nnz >= MAX_NNZ) {
                    fprintf(stderr, "Error: NNZ limit (%d) exceeded\n", MAX_NNZ);
                    exit(EXIT_FAILURE);
                }
                mat->values [mat->nnz] = 1;
                mat->col_idx[mat->nnz] = col;
                mat->nnz++;
            }
        }
    }

    mat->row_ptr[num_lines] = mat->nnz;
    mat->num_cols = vocab->size;
}


static int csr_get(const CSRMatrix *mat, int row, int col)
{
    for (int k = mat->row_ptr[row]; k < mat->row_ptr[row + 1]; k++)
        if (mat->col_idx[k] == col) return mat->values[k];
    return 0;
}


static void print_corpus(const char **lines, int n)
{
    printf("=== Corpus ===\n");
    for (int i = 0; i < n; i++)
        printf("  [%2d] %s\n", i, lines[i]);
}

static void print_vocabulary(const Vocabulary *v)
{
    printf("\n=== Vocabulary (%d words) ===\n", v->size);
    for (int i = 0; i < v->size; i++)
        printf("  [%2d] %s\n", i, v->vocab[i]);
}

static void print_matrix(const CSRMatrix *mat, const Vocabulary *vocab)
{
    printf("\n=== Term-Frequency Matrix (rows=lines, cols=words) ===\n");

   
    printf("%4s", "");
    for (int j = 0; j < vocab->size; j++)
        printf(" %3d", j);
    printf("\n");

  
    for (int i = 0; i < mat->num_rows; i++) {
        printf("[%2d]", i);
        for (int j = 0; j < vocab->size; j++)
            printf(" %3d", csr_get(mat, i, j));
        printf("\n");
    }
}

static void print_memory_report(const CSRMatrix *mat)
{
    int dense_bytes = mat->num_rows * MAX_WORDS * (int)sizeof(int);
    int csr_bytes   = mat->nnz  * 2 * (int)sizeof(int) 
                    + (mat->num_rows + 1) * (int)sizeof(int); /* row_ptr */

    printf("\n=== Memory Report ===\n");
    printf("  Dense matrix : %6d bytes\n", dense_bytes);
    printf("  CSR matrix   : %6d bytes\n", csr_bytes);
    printf("  Savings      : ~%.1f%%\n",
           100.0 * (dense_bytes - csr_bytes) / dense_bytes);
}


int main(void)
{
    static Vocabulary vocab = {0};
    static CSRMatrix  mat   = {0};

    csr_build(&mat, &vocab, corpus, MAX_LINES);

    print_corpus(corpus, MAX_LINES);
    print_vocabulary(&vocab);
    print_matrix(&mat, &vocab);
    print_memory_report(&mat);

    return EXIT_SUCCESS;
}