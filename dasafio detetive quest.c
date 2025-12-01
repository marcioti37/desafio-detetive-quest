#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HASH_SIZE 101
#define MAX_NOME 64
#define MAX_DESC 128

// -------------------- ESTRUTURA: Mapa da Mansao (Arvore Binaria) --------------------

typedef struct Room {
    char nome[MAX_NOME];
    struct Room* esquerda;
    struct Room* direita;
} Room;

Room* criarRoom(const char* nome) {
    Room* r = (Room*) malloc(sizeof(Room));
    if (!r) {
        printf("Erro ao alocar memoria para room.\n");
        exit(1);
    }
    strncpy(r->nome, nome, MAX_NOME-1);
    r->nome[MAX_NOME-1] = '\0';
    r->esquerda = r->direita = NULL;
    return r;
}

// Insercao manual orientada (nao eh BST por nome, mas para construir mapa)
void anexarEsquerda(Room* pai, Room* filho) {
    if (!pai) return;
    pai->esquerda = filho;
}
void anexarDireita(Room* pai, Room* filho) {
    if (!pai) return;
    pai->direita = filho;
}

void mostrarMapaRec(Room* raiz, int nivel) {
    if (!raiz) return;
    mostrarMapaRec(raiz->direita, nivel + 1);
    for (int i = 0; i < nivel; i++) printf("    ");
    printf("|- %s\n", raiz->nome);
    mostrarMapaRec(raiz->esquerda, nivel + 1);
}

Room* buscarRoom(Room* raiz, const char* nome) {
    if (!raiz) return NULL;
    if (strcmp(raiz->nome, nome) == 0) return raiz;
    Room* r = buscarRoom(raiz->esquerda, nome);
    if (r) return r;
    return buscarRoom(raiz->direita, nome);
}

// Free recursivo
void liberarMapa(Room* raiz) {
    if (!raiz) return;
    liberarMapa(raiz->esquerda);
    liberarMapa(raiz->direita);
    free(raiz);
}

// -------------------- ESTRUTURA: Pistas (Arvore de Busca por descricao) --------------------

typedef struct Pista {
    char descricao[MAX_DESC];
    char categoria[40];
    struct Pista* esquerda;
    struct Pista* direita;
} Pista;

Pista* criarPista(const char* descricao, const char* categoria) {
    Pista* p = (Pista*) malloc(sizeof(Pista));
    if (!p) {
        printf("Erro ao alocar memoria para pista.\n");
        exit(1);
    }
    strncpy(p->descricao, descricao, MAX_DESC-1);
    p->descricao[MAX_DESC-1] = '\0';
    strncpy(p->categoria, categoria, 39);
    p->categoria[39] = '\0';
    p->esquerda = p->direita = NULL;
    return p;
}

// BST insert por descricao (ordenacao lexicografica)
Pista* inserirPista(Pista* raiz, const char* descricao, const char* categoria) {
    if (!raiz) return criarPista(descricao, categoria);
    int cmp = strcmp(descricao, raiz->descricao);
    if (cmp < 0) raiz->esquerda = inserirPista(raiz->esquerda, descricao, categoria);
    else if (cmp > 0) raiz->direita = inserirPista(raiz->direita, descricao, categoria);
    else {
        // ja existe: atualiza categoria
        strncpy(raiz->categoria, categoria, 39);
        raiz->categoria[39] = '\0';
    }
    return raiz;
}

Pista* buscarPista(Pista* raiz, const char* descricao) {
    if (!raiz) return NULL;
    int cmp = strcmp(descricao, raiz->descricao);
    if (cmp == 0) return raiz;
    if (cmp < 0) return buscarPista(raiz->esquerda, descricao);
    return buscarPista(raiz->direita, descricao);
}

void mostrarPistasInOrder(Pista* raiz) {
    if (!raiz) return;
    mostrarPistasInOrder(raiz->esquerda);
    printf("Descricao: %s | Categoria: %s\n", raiz->descricao, raiz->categoria);
    mostrarPistasInOrder(raiz->direita);
}

void liberarPistas(Pista* raiz) {
    if (!raiz) return;
    liberarPistas(raiz->esquerda);
    liberarPistas(raiz->direita);
    free(raiz);
}

// -------------------- ESTRUTURA: Tabela Hash (associar pista -> suspeito) --------------------

typedef struct Evidencia {
    char pista[MAX_DESC];
    char suspeito[MAX_NOME];
    struct Evidencia* proximo;
} Evidencia;

typedef struct {
    Evidencia* buckets[HASH_SIZE];
} HashTable;

unsigned int hash(const char* s) {
    unsigned long h = 5381;
    int c;
    while ((c = *s++))
        h = ((h << 5) + h) + c; // djb2
    return (unsigned int)(h % HASH_SIZE);
}

void inicializarHash(HashTable* ht) {
    for (int i = 0; i < HASH_SIZE; i++) ht->buckets[i] = NULL;
}

void adicionarEvidencia(HashTable* ht, const char* pista, const char* suspeito) {
    unsigned int idx = hash(pista);
    Evidencia* node = (Evidencia*) malloc(sizeof(Evidencia));
    if (!node) {
        printf("Erro ao alocar memoria para evidencia.\n");
        exit(1);
    }
    strncpy(node->pista, pista, MAX_DESC-1);
    node->pista[MAX_DESC-1] = '\0';
    strncpy(node->suspeito, suspeito, MAX_NOME-1);
    node->suspeito[MAX_NOME-1] = '\0';
    node->proximo = ht->buckets[idx];
    ht->buckets[idx] = node;
}

Evidencia* buscarEvidencia(HashTable* ht, const char* pista) {
    unsigned int idx = hash(pista);
    Evidencia* cur = ht->buckets[idx];
    while (cur) {
        if (strcmp(cur->pista, pista) == 0) return cur;
        cur = cur->proximo;
    }
    return NULL;
}

void mostrarHash(HashTable* ht) {
    printf("\n--- Tabela de Evidencias (pista -> suspeito) ---\n");
    for (int i = 0; i < HASH_SIZE; i++) {
        Evidencia* cur = ht->buckets[i];
        if (!cur) continue;
        printf("Bucket %d:\n", i);
        while (cur) {
            printf("  Pista: %s  -> Suspeito: %s\n", cur->pista, cur->suspeito);
            cur = cur->proximo;
        }
    }
}

void liberarHash(HashTable* ht) {
    for (int i = 0; i < HASH_SIZE; i++) {
        Evidencia* cur = ht->buckets[i];
        while (cur) {
            Evidencia* prox = cur->proximo;
            free(cur);
            cur = prox;
        }
        ht->buckets[i] = NULL;
    }
}

// -------------------- FUNCOES AUXILIARES / INTERACAO --------------------

void limparBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

void lerLinha(char* buffer, int tamanho) {
    if (fgets(buffer, tamanho, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    // remove newline
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len-1] == '\n') buffer[len-1] = '\0';
}

// Menu simples para interagir
int menu() {
    printf("\n===== MENU PRINCIPAL =====\n");
    printf("1 - Mostrar mapa da mansao\n");
    printf("2 - Buscar room por nome e mover detetive\n");
    printf("3 - Inserir pista (arvore de busca)\n");
    printf("4 - Mostrar todas as pistas (em ordem)\n");
    printf("5 - Associar pista a suspeito (hash)\n");
    printf("6 - Buscar suspeito por pista\n");
    printf("7 - Mostrar tabela hash\n");
    printf("0 - Sair\n");
    printf("Escolha: ");
    int op;
    if (scanf(\"%d\", &op) != 1) {
        limparBuffer();
        return -1;
    }
    limparBuffer();
    return op;
}

// -------------------- MAIN --------------------

int main() {
    // Construir um mapa de exemplo (mansao)
    Room* raiz = criarRoom(\"Entrada\");
    Room* sala = criarRoom(\"Sala\");
    Room* cozinha = criarRoom(\"Cozinha\");
    Room* escritorio = criarRoom(\"Escritorio\");
    Room* quarto = criarRoom(\"Quarto\");
    Room* sotao = criarRoom(\"Sotao\");
    Room* jardim = criarRoom(\"Jardim\");

    // montar um mapa simples:
    //          Entrada
    //         /       \\
    //      Sala      Cozinha
    //     /   \\       /   \\
    // Escritorio Quarto Sotao Jardim
    anexarEsquerda(raiz, sala);
    anexarDireita(raiz, cozinha);
    anexarEsquerda(sala, escritorio);
    anexarDireita(sala, quarto);
    anexarEsquerda(cozinha, sotao);
    anexarDireita(cozinha, jardim);

    Room* posicao = raiz; // detetive comeca na entrada

    Pista* arvorePistas = NULL;
    HashTable ht;
    inicializarHash(&ht);

    int opc;
    char buffer[MAX_DESC];
    while (1) {
        opc = menu();
        if (opc == -1) {
            printf(\"Entrada invalida. Tente novamente.\\n\");
            continue;
        }
        if (opc == 0) break;

        switch (opc) {
            case 1:
                printf(\"\\nMapa da mansao (visual):\\n\");
                mostrarMapaRec(raiz, 0);
                printf(\"Posicao atual do detetive: %s\\n\", posicao->nome);
                break;

            case 2: {
                printf(\"Nome do room para mover (ex: Sala): \");
                lerLinha(buffer, MAX_DESC);
                Room* destino = buscarRoom(raiz, buffer);
                if (destino) {
                    posicao = destino;
                    printf(\"Detetive movido para: %s\\n\", posicao->nome);
                } else {
                    printf(\"Room nao encontrado no mapa.\\n\");
                }
                break;
            }

            case 3: {
                char categoria[40];
                printf(\"Descricao da pista (unica): \");
                lerLinha(buffer, MAX_DESC);
                printf(\"Categoria da pista: \");
                lerLinha(categoria, 40);
                arvorePistas = inserirPista(arvorePistas, buffer, categoria);
                printf(\"Pista inserida: %s | Categoria: %s\\n\", buffer, categoria);
                break;
            }

            case 4:
                printf(\"\\nListagem de todas as pistas (ordenadas por descricao):\\n\");
                mostrarPistasInOrder(arvorePistas);
                break;

            case 5: {
                char suspeito[MAX_NOME];
                printf(\"Descricao da pista para associar: \");
                lerLinha(buffer, MAX_DESC);
                Pista* p = buscarPista(arvorePistas, buffer);
                if (!p) {
                    printf(\"Pista nao encontrada. Insira a pista primeiro.\\n\");
                } else {
                    printf(\"Nome do suspeito: \");
                    lerLinha(suspeito, MAX_NOME);
                    adicionarEvidencia(&ht, buffer, suspeito);
                    printf(\"Associacao adicionada: %s -> %s\\n\", buffer, suspeito);
                }
                break;
            }

            case 6: {
                printf(\"Descricao da pista para buscar suspeito: \");
                lerLinha(buffer, MAX_DESC);
                Evidencia* e = buscarEvidencia(&ht, buffer);
                if (!e) {
                    printf(\"Nenhuma associacao encontrada para essa pista.\\n\");
                } else {
                    printf(\"Pista: %s -> Suspeito: %s\\n\", e->pista, e->suspeito);
                    // se houver mais de uma associacao no mesmo bucket, mostrando todas:
                    unsigned int idx = hash(buffer);
                    Evidencia* cur = ht.buckets[idx];
                    while (cur) {
                        if (strcmp(cur->pista, buffer) == 0)
                            printf(\"  -> %s\\n\", cur->suspeito);
                        cur = cur->proximo;
                    }
                }
                break;
            }

            case 7:
                mostrarHash(&ht);
                break;

            default:
                printf(\"Opcao invalida. Tente novamente.\\n\");
                break;
        }
    }

    printf(\"Encerrando... liberando memoria.\\n\");
    liberarMapa(raiz);
    liberarPistas(arvorePistas);
    liberarHash(&ht);

    return 0;
}
