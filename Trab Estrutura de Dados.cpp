/* =========================================================
   Fila de Supermercado com Prioridade + Historico
   Estrutura: Lista Encadeada (Queue)

   Filas (ordem de prioridade):
     1. VIP         - funcionarios e gestores
     2. Preferencial - idosos, gestantes, PCD
     3. Normal       - demais clientes

   Historico: lista encadeada dos ja atendidos
   Contadores: entradas e atendimentos por fila

   ========================================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- Definicoes --------------------------------------- */
#define MAX_NOME 50

/* Tipos de fila */
#define FILA_VIP   2
#define FILA_PREF  1
#define FILA_NORM  0

/* --- Estrutura do Cliente (no da fila) ---------------- */
typedef struct Cliente {
    int  id;
    char nome[MAX_NOME];
    int  itens;
    int  tipo_fila;       /* FILA_VIP, FILA_PREF ou FILA_NORM */
    struct Cliente *prox;
} Cliente;

/* --- Estrutura da Fila --------------------------------- */
typedef struct {
    Cliente   *inicio;
    Cliente   *fim;
    int        tamanho;
    int        total_entrou;    /* contador: quantos ja entraram */
    int        total_atendido;  /* contador: quantos ja foram atendidos */
    char       label[20];       /* nome da fila para exibicao */
} Fila;

/* --- No do Historico ---------------------------------- */
typedef struct NoHist {
    int  id;
    char nome[MAX_NOME];
    int  itens;
    char fila_origem[20];
    struct NoHist *prox;
} NoHist;

/* --- Historico de Atendimentos ------------------------ */
typedef struct {
    NoHist *inicio;
    int     total;
} Historico;

/* --- Variavel global de ID ---------------------------- */
int proximo_id = 1;

/* =========================================================
   FUNCOES DA FILA
   ========================================================= */

void inicializar_fila(Fila *f, const char *label) {
    f->inicio         = NULL;
    f->fim            = NULL;
    f->tamanho        = 0;
    f->total_entrou   = 0;
    f->total_atendido = 0;
    strncpy(f->label, label, 19);
    f->label[19] = '\0';
}

/* Insere cliente no final da fila */
void enqueue(Fila *f, const char *nome, int itens, int tipo_fila) {
    Cliente *novo = (Cliente *) malloc(sizeof(Cliente));
    if (!novo) {
        printf("ERRO: memoria insuficiente!\n");
        return;
    }

    novo->id        = proximo_id++;
    novo->itens     = itens;
    novo->tipo_fila = tipo_fila;
    strncpy(novo->nome, nome, MAX_NOME - 1);
    novo->nome[MAX_NOME - 1] = '\0';
    novo->prox = NULL;

    if (f->fim == NULL) {
        f->inicio = f->fim = novo;
    } else {
        f->fim->prox = novo;
        f->fim       = novo;
    }
    f->tamanho++;
    f->total_entrou++;

    printf("\n>>> [#%d] %-20s -> Fila %-13s | %d item(s)\n",
           novo->id, novo->nome, f->label, itens);
}

/* Remove e retorna o primeiro da fila */
Cliente *dequeue(Fila *f) {
    if (f->inicio == NULL) return NULL;

    Cliente *removido = f->inicio;
    f->inicio         = f->inicio->prox;
    if (f->inicio == NULL) f->fim = NULL;
    removido->prox = NULL;
    f->tamanho--;
    f->total_atendido++;
    return removido;
}

/* =========================================================
   FUNCOES DO HISTORICO
   ========================================================= */

void inicializar_historico(Historico *h) {
    h->inicio = NULL;
    h->total  = 0;
}

/* Registra cliente atendido no historico */
void registrar_historico(Historico *h, Cliente *c, const char *fila_origem) {
    NoHist *novo = (NoHist *) malloc(sizeof(NoHist));
    if (!novo) {
        printf("ERRO: memoria insuficiente para historico!\n");
        return;
    }

    novo->id    = c->id;
    novo->itens = c->itens;
    strncpy(novo->nome, c->nome, MAX_NOME - 1);
    novo->nome[MAX_NOME - 1] = '\0';
    strncpy(novo->fila_origem, fila_origem, 19);
    novo->fila_origem[19] = '\0';
    novo->prox = NULL;

    /* Insere no final para manter ordem cronologica */
    if (h->inicio == NULL) {
        h->inicio = novo;
    } else {
        NoHist *cur = h->inicio;
        while (cur->prox) cur = cur->prox;
        cur->prox = novo;
    }
    h->total++;
}

/* Exibe o historico completo de atendimentos */
void exibir_historico(Historico *h) {
    printf("\n|===============================================|\n");
    printf("|           HISTORICO DE ATENDIMENTOS           |\n");
    printf("|===============================================|\n");

    if (h->inicio == NULL) {
        printf("|  Nenhum cliente atendido ainda.              |\n");
        printf("|===============================================|\n");
        return;
    }

    NoHist *cur = h->inicio;
    int ordem = 1;
    while (cur) {
        printf("|  %2d. #%-4d %-18s %-12s %2d itens |\n",
               ordem++, cur->id, cur->nome,
               cur->fila_origem, cur->itens);
        cur = cur->prox;
    }
    printf("|===============================================|\n");
    printf("|  Total atendidos: %-3d                        |\n", h->total);
    printf("|===============================================|\n");
}

/* Libera memoria do historico */
void liberar_historico(Historico *h) {
    NoHist *cur = h->inicio;
    while (cur) {
        NoHist *prox = cur->prox;
        free(cur);
        cur = prox;
    }
    inicializar_historico(h);
}

/* =========================================================
   ATENDIMENTO COM PRIORIDADE
   ========================================================= */

/*
   Ordem de prioridade:
     1o VIP  -> 2o Preferencial -> 3o Normal
*/
void atender_proximo(Fila *vip, Fila *pref, Fila *norm, Historico *h) {
    Cliente *c = NULL;
    char fila_origem[20];

    if (vip->tamanho > 0) {
        c = dequeue(vip);
        strcpy(fila_origem, vip->label);
    } else if (pref->tamanho > 0) {
        c = dequeue(pref);
        strcpy(fila_origem, pref->label);
    } else if (norm->tamanho > 0) {
        c = dequeue(norm);
        strcpy(fila_origem, norm->label);
    } else {
        printf("\n>>> Nenhum cliente aguardando no momento.\n");
        return;
    }

    printf("\n>>> Atendendo: [#%d] %-18s | Fila: %-12s | %d item(s)\n",
           c->id, c->nome, fila_origem, c->itens);

    registrar_historico(h, c, fila_origem);
    free(c);
}

/* =========================================================
   EXIBICAO
   ========================================================= */

void exibir_fila(Fila *f) {
    printf("\n--- Fila %-13s | Na fila: %d | Entrou: %d | Atendido: %d ---\n",
           f->label, f->tamanho, f->total_entrou, f->total_atendido);

    if (f->inicio == NULL) {
        printf("    (vazia)\n");
        return;
    }
    Cliente *cur = f->inicio;
    int pos = 1;
    while (cur) {
        printf("  %d. #%-4d %-20s %d item(s)\n",
               pos++, cur->id, cur->nome, cur->itens);
        cur = cur->prox;
    }
}

void exibir_todas_filas(Fila *vip, Fila *pref, Fila *norm) {
    printf("\n|===============================================|\n");
    printf("|              ESTADO DAS FILAS                 |\n");
    printf("|===============================================|\n");
    exibir_fila(vip);
    exibir_fila(pref);
    exibir_fila(norm);
}

void exibir_resumo(Fila *vip, Fila *pref, Fila *norm, Historico *h) {
    int total_entrou   = vip->total_entrou   + pref->total_entrou   + norm->total_entrou;
    int total_atendido = vip->total_atendido + pref->total_atendido + norm->total_atendido;
    int total_aguard   = vip->tamanho        + pref->tamanho        + norm->tamanho;

    printf("\n|===============================================|\n");
    printf("|                   RESUMO GERAL                |\n");
    printf("|===============================================|\n");
    printf("|  %-14s | Entrou: %3d | Atendido: %3d     |\n",
           vip->label,  vip->total_entrou,  vip->total_atendido);
    printf("|  %-14s | Entrou: %3d | Atendido: %3d     |\n",
           pref->label, pref->total_entrou, pref->total_atendido);
    printf("|  %-14s | Entrou: %3d | Atendido: %3d     |\n",
           norm->label, norm->total_entrou, norm->total_atendido);
    printf("|===============================================|\n");
    printf("|  Total entrou   : %-3d                        |\n", total_entrou);
    printf("|  Total atendido : %-3d                        |\n", total_atendido);
    printf("|  Aguardando     : %-3d                        |\n", total_aguard);
    printf("|===============================================|\n");
}

/* =========================================================
   LIBERAR TUDO
   ========================================================= */

void liberar_fila(Fila *f) {
    Cliente *cur = f->inicio;
    while (cur) {
        Cliente *prox = cur->prox;
        free(cur);
        cur = prox;
    }
    f->inicio  = NULL;
    f->fim     = NULL;
    f->tamanho = 0;
}

/* =========================================================
   MENU
   ========================================================= */

void exibir_menu(void) {
    printf("\n|======================================|\n");
    printf("|     CAIXA DO SUPERMERCADO - MENU     |\n");
    printf("|======================================|\n");
    printf("| 1. Adicionar cliente VIP             |\n");
    printf("| 2. Adicionar cliente preferencial    |\n");
    printf("| 3. Adicionar cliente normal          |\n");
    printf("| 4. Atender proximo cliente           |\n");
    printf("| 5. Exibir filas                      |\n");
    printf("| 6. Exibir historico de atendimentos  |\n");
    printf("| 7. Exibir resumo geral               |\n");
    printf("| 8. Limpar tudo                       |\n");
    printf("| 0. Sair                              |\n");
    printf("|======================================|\n");
    printf("Opcao: ");
}

/* =========================================================
   MAIN
   ========================================================= */

int main(void) {
    Fila      fila_vip, fila_pref, fila_norm;
    Historico historico;

    inicializar_fila(&fila_vip,  "VIP");
    inicializar_fila(&fila_pref, "PREFERENCIAL");
    inicializar_fila(&fila_norm, "NORMAL");
    inicializar_historico(&historico);

    int  opcao;
    char nome[MAX_NOME];
    int  itens;

    printf("=== Simulador de Fila de Supermercado ===\n");
    printf("  Prioridade: VIP > Preferencial > Normal\n");

    do {
        exibir_menu();
        scanf("%d", &opcao);
        getchar(); /* limpa '\n' do buffer */

        switch (opcao) {

            case 1:
                printf("Nome do cliente VIP: ");
                fgets(nome, MAX_NOME, stdin);
                nome[strcspn(nome, "\n")] = '\0';
                printf("Quantidade de itens: ");
                scanf("%d", &itens);
                getchar();
                enqueue(&fila_vip, nome, itens, FILA_VIP);
                break;

            case 2:
                printf("Nome do cliente preferencial: ");
                fgets(nome, MAX_NOME, stdin);
                nome[strcspn(nome, "\n")] = '\0';
                printf("Quantidade de itens: ");
                scanf("%d", &itens);
                getchar();
                enqueue(&fila_pref, nome, itens, FILA_PREF);
                break;

            case 3:
                printf("Nome do cliente: ");
                fgets(nome, MAX_NOME, stdin);
                nome[strcspn(nome, "\n")] = '\0';
                printf("Quantidade de itens: ");
                scanf("%d", &itens);
                getchar();
                enqueue(&fila_norm, nome, itens, FILA_NORM);
                break;

            case 4:
                atender_proximo(&fila_vip, &fila_pref, &fila_norm, &historico);
                break;

            case 5:
                exibir_todas_filas(&fila_vip, &fila_pref, &fila_norm);
                break;

            case 6:
                exibir_historico(&historico);
                break;

            case 7:
                exibir_resumo(&fila_vip, &fila_pref, &fila_norm, &historico);
                break;

            case 8:
                liberar_fila(&fila_vip);
                liberar_fila(&fila_pref);
                liberar_fila(&fila_norm);
                liberar_historico(&historico);
                proximo_id = 1;
                printf("\n>>> Tudo limpo com sucesso.\n");
                break;

            case 0:
                printf("\nEncerrando... Ate mais!\n");
                break;

            default:
                printf("\nOpcao invalida. Tente novamente.\n");
        }

    } while (opcao != 0);

    /* Libera toda a memoria antes de encerrar */
    liberar_fila(&fila_vip);
    liberar_fila(&fila_pref);
    liberar_fila(&fila_norm);
    liberar_historico(&historico);

    return 0;
}