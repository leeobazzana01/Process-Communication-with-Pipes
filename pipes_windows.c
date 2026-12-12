#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <io.h>      //windows: no lugar de unistd.h (read, write, close, _pipe)
#include <process.h> //windows: _spawnl, usado no lugar do fork
#include <fcntl.h>
#include <math.h>
#include <windows.h> //threads (CreateThread)

#define MAXBUFF 1024 //define o tamanho total dos buffers, o total de caracteres que 'read' e 'write' tem como limite
#define MAXBUFF_SZ "1023" //usado com scanf para realizar a leitura dos caracteres, concatenando com o \0

//prototipagem das funções recebendo dois inteiros (descritores de pipe) e nao retornando nada.
void client(int, int);
void server(int, int);

//prototipagem da funcao que testa se a entrada e int ou float
int tipo_numero(char s[]);

//prototipagem das funções de cálculo das estimativas
float media_simples(int tamanho, float notas[]);
float media_aparada(int tamanho, int percentual, float notas[]);
float mediana(int tamanho, float notas[]);
float moda(int tamanho, float notas[]);
float amplitude(int tamanho, float notas[]);
float desvio_padrao(int tamanho, float notas[]);

int main(int argc, char *argv[]){
    intptr_t descritor;
    int pipe1[2]; //pai -> filho: pai escreve em pipe1[1], filho le em pipe1[0]
    int pipe2[2]; //filho -> pai: filho escreve em pipe2[1], pai le em pipe2[0]
    char arg[4][16];

    //no windows nao existe fork: o filho e este mesmo programa executado de novo,
    //recebendo pelos argumentos os numeros dos descritores dos pipes (que ele herda do pai)
    if(argc == 5){
        pipe1[0] = atoi(argv[1]);
        pipe1[1] = atoi(argv[2]);
        pipe2[0] = atoi(argv[3]);
        pipe2[1] = atoi(argv[4]);
        descritor = 0; //igual ao retorno do fork no filho
    }
    else{
        if((_pipe(pipe1, MAXBUFF, _O_BINARY) < 0) || (_pipe(pipe2, MAXBUFF, _O_BINARY) < 0)){
            printf("\nErro na chamada pipe!\n\n");
            exit(0);
        }

        sprintf(arg[0], "%d", pipe1[0]);
        sprintf(arg[1], "%d", pipe1[1]);
        sprintf(arg[2], "%d", pipe2[0]);
        sprintf(arg[3], "%d", pipe2[1]);

        //cria o processo filho sem esperar por ele (retorna o handle do filho, > 0, ou -1 se der erro)
        descritor = _spawnl(_P_NOWAIT, argv[0], "filho", arg[0], arg[1], arg[2], arg[3], NULL);
    }

    if (descritor < 0){
        printf("\nErro na criacao do processo filho!\n");
        exit(0);
    }
    else if(descritor > 0){
        close(pipe1[0]);
        close(pipe2[1]);

        client(pipe2[0], pipe1[1]); //chama cliente no pai

        close(pipe1[1]);
        close(pipe2[0]);
        exit(0);
    }
    else{
        close(pipe1[1]);
        close(pipe2[0]);

        server(pipe1[0], pipe2[1]); //chama servidor no filho

        close(pipe1[0]);
        close(pipe2[1]);
        exit(0);
    }
    return(0);
}

//verifica se a string digitada e um numero
//retorna 0 se for invalido (letra, palavra...), 1 se for inteiro e 2 se for float
//aceita virgula ou ponto como separador decimal (a virgula vira ponto)
int tipo_numero(char s[]){
    int i = 0, digitos = 0, separadores = 0;

    if(s[0] == '+' || s[0] == '-')   //sinal opcional no inicio
        i = 1;

    for(; s[i] != '\0'; i++){
        if(s[i] >= '0' && s[i] <= '9')
            digitos++;
        else if(s[i] == '.' || s[i] == ','){
            separadores++;
            s[i] = '.';              //7,5 vira 7.5
        }
        else
            return 0;                //qualquer outro caractere: nao e numero
    }

    if(digitos == 0 || separadores > 1)
        return 0;
    if(separadores == 0)
        return 1;                    //inteiro
    return 2;                        //float
}

void client(int readfd, int writefd){
    //readfd: leitura do pipe2[0]
    //writefd: escrita no pipe1[1]

    char buff[MAXBUFF] = {0};
    char nome[MAXBUFF] = {0};
    int n, tipo, total = 0, fd = 1;
    FILE *arq;

    //le o nome do arquivo e cria o arquivo
    printf("\nInforme o nome do arquivo: ");
    n = scanf("%"MAXBUFF_SZ"[^\n]%*c", nome);
    if(n < 1){
        printf("\nFuncao client: erro ao ler o nome do arquivo!\n");
        exit(0);
    }

    if((arq = fopen(nome, "w")) == NULL){
        printf("\nFuncao client: erro ao criar o arquivo %s!\n", nome);
        exit(0);
    }

    //loop: le os valores ate o usuario digitar q
    while(1){
        printf("\nDigite um valor inteiro ou float ou pressione q pra encerrar: ");
        if(scanf("%"MAXBUFF_SZ"s", buff) != 1)   //fim da entrada (Ctrl+D)
            break;

        if(strcmp(buff, "q") == 0)
            break;

        tipo = tipo_numero(buff);
        if(tipo == 0){
            printf("Erro: '%s' nao e um numero inteiro nem float! Digite novamente.\n", buff);
            continue;
        }

        fprintf(arq, "%s\n", buff);   //grava o valor no arquivo, um por linha
        total++;
        if(tipo == 1)
            printf("Valor %s aceito (inteiro).\n", buff);
        else
            printf("Valor %s aceito (float).\n", buff);
    }
    fclose(arq);   //fecha antes de enviar, para os valores estarem gravados no disco

    printf("\n%d valor(es) gravado(s) em %s. Enviando ao servidor...\n", total, nome);
    fflush(stdout); //esvazia o buffer do printf antes de usar write direto na tela

    //envia o nome do arquivo p o filho pelo pipe1
    n = strlen(nome);
    if (write(writefd, nome, n) != n){
        printf("\nFuncao client: erro no envio do nome do arquivo!\n");
        exit(0);
    }

    //le os dados vindos do servidor e escreve-os p saida padrao (video)
    while((n = read(readfd, buff, MAXBUFF)) > 0){
        if(write(fd, buff, n) != n){
            printf("\nFuncao client: erro na escrita para o video!\n");
            exit(0);
        }
    }
    if(n < 0){
        printf("\n\nFuncao client: erro na leitura do pipe!\n");
        exit(0);
    }
    return;
}

//SERVIDOR
//recebe pelo pipe o nome do arquivo enviado pelo client
//abre o arquivo e lê tds os valores numericos
//calcula as estimativas estatisticas
//grava os resultados no arquivo e devolve ao client pelo pipe
#define PERCENTUAL_APARADA 10   //remove 10% de cada ponta p media aparada

//envia uma msg para o client pelo pipe
static void envia_msg(int writefd, const char *msg){
    int n = strlen(msg);
    if(write(writefd, msg, n) != n){
        fprintf(stderr, "\nFuncao server: erro no envio da mensagem pelo pipe!\n");
        exit(1);
    }
}

//compara dois floats
static int compara_float(const void *a, const void *b){
    float x = *(const float *)a;
    float y = *(const float *)b;
    return (x > y) - (x < y);
}

//cópia ordenada do vetor
static float *copia_ordenada(int tamanho, float notas[]){
    float *copia = malloc(tamanho * sizeof(float));
    if(copia == NULL){
        fprintf(stderr, "\nFuncao server: erro de alocacao de memoria!\n");
        exit(1);
    }
    memcpy(copia, notas, tamanho * sizeof(float));
    qsort(copia, tamanho, sizeof(float), compara_float);
    return copia;
}

//THREADS: uma thread para cada estimativa
#define NUM_THREADS 6

//dados de cada thread: qual calculo fazer, os valores e onde guardar o resultado
typedef struct{
    int calculo;      //0 a 5: qual estimativa essa thread calcula
    int tamanho;
    float *notas;     //as threads so leem o vetor, nenhuma altera
    float resultado;
} Tarefa;

//funcao executada por cada thread
static DWORD WINAPI thread_calculo(LPVOID arg){
    Tarefa *t = (Tarefa *)arg;
    switch(t->calculo){
        case 0: t->resultado = media_simples(t->tamanho, t->notas); break;
        case 1: t->resultado = media_aparada(t->tamanho, PERCENTUAL_APARADA, t->notas); break;
        case 2: t->resultado = mediana(t->tamanho, t->notas); break;
        case 3: t->resultado = moda(t->tamanho, t->notas); break;
        case 4: t->resultado = amplitude(t->tamanho, t->notas); break;
        case 5: t->resultado = desvio_padrao(t->tamanho, t->notas); break;
    }
    return 0;
}

void server(int readfd, int writefd){
    char buff[MAXBUFF] = {0};
    char nome_saida[MAXBUFF + 16];
    int n, fd;
    FILE *arq, *saida;
    float *notas = NULL, valor;
    int tamanho = 0, capacidade = 16;
    int i;
    HANDLE threads[NUM_THREADS];
    Tarefa tarefas[NUM_THREADS];

    //recebe o nome do arquivo pelo pipe1
    if((n = read(readfd, buff, MAXBUFF - 1)) <= 0){
        fprintf(stderr, "\nFuncao server: erro no recebimento do nome do arquivo!\n");
        exit(1);
    }
    buff[n] = '\0';

    //abre o arquivo somente para leitura
    if((fd = open(buff, O_RDONLY)) < 0){
        envia_msg(writefd, "\nErro: servidor nao consegue abrir o arquivo solicitado!\n");
        return;
    }
    snprintf(nome_saida, sizeof(nome_saida), "%s.resultado", buff);

    // transforma o descritor em FILE* p usar fscanf
    if((arq = fdopen(fd, "r")) == NULL){
        close(fd);
        envia_msg(writefd, "\nErro: servidor nao consegue ler o arquivo!\n");
        return;
    }

    //percorre tds os valores do arquivo
    notas = malloc(capacidade * sizeof(float));
    if(notas == NULL){
        fclose(arq);
        envia_msg(writefd, "\nErro: servidor sem memoria!\n");
        return;
    }
    while(fscanf(arq, "%f", &valor) == 1){
        if(tamanho == capacidade){
            float *tmp;
            capacidade *= 2;
            tmp = realloc(notas, capacidade * sizeof(float));
            if(tmp == NULL){
                free(notas);
                fclose(arq);
                envia_msg(writefd, "\nErro: servidor sem memoria!\n");
                return;
            }
            notas = tmp;
        }
        notas[tamanho++] = valor;
    }
    fclose(arq); //fecha o fd

    if(tamanho == 0){
        free(notas);
        envia_msg(writefd, "\nErro: o arquivo nao contem valores numericos!\n");
        return;
    }

    //cria uma thread para cada estimativa
    for(i = 0; i < NUM_THREADS; i++){
        tarefas[i].calculo = i;
        tarefas[i].tamanho = tamanho;
        tarefas[i].notas = notas;
        if((threads[i] = CreateThread(NULL, 0, thread_calculo, &tarefas[i], 0, NULL)) == NULL){
            envia_msg(writefd, "\nErro: servidor nao conseguiu criar as threads!\n");
            exit(1);
        }
    }

    //espera todas as threads terminarem antes de usar os resultados
    WaitForMultipleObjects(NUM_THREADS, threads, TRUE, INFINITE);
    for(i = 0; i < NUM_THREADS; i++)
        CloseHandle(threads[i]);

    //monta a resposta com o resultado de cada thread
    snprintf(buff, MAXBUFF,
        "\n===== Estimativas estatisticas (%d valores) =====\n"
        "Media simples ........... %.2f\n"
        "Media aparada (%d%%) ..... %.2f\n"
        "Mediana ................. %.2f\n"
        "Moda .................... %.2f\n"
        "Amplitude ............... %.2f\n"
        "Desvio padrao ........... %.2f\n",
        tamanho,
        tarefas[0].resultado,
        PERCENTUAL_APARADA, tarefas[1].resultado,
        tarefas[2].resultado,
        tarefas[3].resultado,
        tarefas[4].resultado,
        tarefas[5].resultado);

    free(notas);

    //grava os resultados em arquivo
    if((saida = fopen(nome_saida, "w")) != NULL){
        fputs(buff, saida);
        fclose(saida);
    }
    else{
        fprintf(stderr, "\nFuncao server: nao foi possivel criar %s\n", nome_saida);
    }

    //devolve o resultado ao client pelo pipe2
    envia_msg(writefd, buff);
    return;
}

//corpo das funções do cálculo de estimativas estatísticas
//as somas usam double para nao perder precisao
float media_simples(int tamanho, float notas[]){
    double soma = 0;
    int i;
    for(i = 0; i < tamanho; i++)
        soma += notas[i];
    return soma / tamanho;
}

//descarta percentual dos menores e dos maiores valores e tira a média
float media_aparada(int tamanho, int percentual, float notas[]){
    int k = (tamanho * percentual) / 100;   //qtos cortar em cada ponta p calcular a media aparada
    float *ord;
    double soma = 0;
    int i;

    if(2 * k >= tamanho)                    //nada sobraria: usa a média simples
        return media_simples(tamanho, notas);

    ord = copia_ordenada(tamanho, notas);
    for(i = k; i < tamanho - k; i++)
        soma += ord[i];
    free(ord);
    return soma / (tamanho - 2 * k);
}

//mediana
float mediana(int tamanho, float notas[]){
    float *ord = copia_ordenada(tamanho, notas);
    float m;
    if(tamanho % 2 == 0)
        m = (ord[tamanho / 2 - 1] + ord[tamanho / 2]) / 2.0f;
    else
        m = ord[tamanho / 2];
    free(ord);
    return m;
}

//valor mais frequente, se tiver empate retorna o menor valor
float moda(int tamanho, float notas[]){
    float *ord = copia_ordenada(tamanho, notas);
    float m = ord[0];
    int i, cont = 1, maior = 1;

    for(i = 1; i < tamanho; i++){
        if(ord[i] == ord[i - 1])
            cont++;
        else
            cont = 1;
        if(cont > maior){
            maior = cont;
            m = ord[i];
        }
    }
    free(ord);
    return m;
}

//amplitude da amostra (maior - menor)
float amplitude(int tamanho, float notas[]){
    float min, max;
    int i;

    if(tamanho < 1)
        return 0;
    min = notas[0];
    max = notas[0];
    for(i = 1; i < tamanho; i++){
        if(notas[i] < min) min = notas[i];
        if(notas[i] > max) max = notas[i];
    }
    return max - min;
}

//desvio padrao amostral (n-1) 
float desvio_padrao(int tamanho, float notas[]){
    double media = 0, soma = 0, dif;
    int i;

    if(tamanho < 2)
        return 0;

    for(i = 0; i < tamanho; i++)
        media += notas[i];
    media = media / tamanho;

    for(i = 0; i < tamanho; i++){
        dif = notas[i] - media;
        soma += dif * dif;
    }
    return sqrt(soma / (tamanho - 1));
}