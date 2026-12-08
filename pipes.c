#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <unistd.h> 
#include <fcntl.h> 
#include <math.h> 

#define MAXBUFF 1024 //define o tamanho total dos buffers, o total de caracteres que 'read' e 'write' tem como limite 
#define MAXBUFF_SZ "1023" //usado com scanf para realizar a leitura dos caracteres, concatenando com o \0

//prototipagem das funções recebendo dois inteiros (descritores de pipe) e nao retornando nada.
void client(int, int); 
void server(int, int);

//prototipagem das funções de cálculo das estimativas
float media_simples(int tamanho, float notas[]);
float media_aparada(int tamanho, int percentual, float notas[]);
float mediana(int tamanho, float notas[]);
float moda(int tamanho, float notas[]);
float amplitude(int tamanho, float notas[]);
float desvio_padrao(int tamanho, float notas[]);

int main(void){
    int descritor;
    int pipe1[2]; //pra comunicação de pai -> filho, no índice zero a comunicação está fechada, em 1 a leitura do pai no filho está aberta
    int pipe2[2]; //pra comunização de filho -> pai, no índice zero fecha a escrita, em 1 a escrita do filho no pai está aberta

    if((pipe(pipe1) < 0) || (pipe(pipe2) < 0)){
        printf("\nErro na chamada pipe!\n\n");
        exit(0);
    }

    if ((descritor = fork()) < 0){
        printf("\nErro na chamada do fork!\n");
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

        server(pipe1[0], pipe2[1]);

        close(pipe1[0]);
        close(pipe2[1]);
        exit(0);
    }
    return(0);
}

void client(int readfd, int writefd){
    //readfd: leitura do pipe2[0]
    //writefd: escrita no pipe1[1]

    char buff[MAXBUFF] = {0};
    int n, fd=1;

    //le o nome do arquivo de entrada padrão (teclado) e envia para o processo filho (servidor) através do pipe
    printf("\nInforme o nome do arquivo: ");
    n = scanf("%"MAXBUFF_SZ"[^\n]%*c", buff);

    if(n<1){
        printf("\nFunção client: erro ao ler o nome do arquivo!\n");
        exit(0);
    }

    //envia o nome do arquivo p o filho pelo pipe1
    n = strlen(buff);
    if (write(writefd, buff, n) != n){
        printf("\nFunção client: erro no envio do nome do arquivo!\n");
        exit(0);
    }

    //le os dados vindos do servidor e escreve-os p saida padrao (video)
    while((n = read(readfd, buff, MAXBUFF)) > 0){
        if(write(fd, buff, n) != n){
            printf("\nFunção client: erro na escrita para o video!\n");
            exit(0);
        }
        else if(n < 0){
            printf("\n\nFuncao client: erro na leitura do pipe!\n");
            exit(0);
        }
    }
    return;
}

//SERVIDOR
//recebe pelo pipe o nome do arquivo enviado pelo client
//abre o arquivo e lê tds os valores numericos
//calcula as estimativas estatisticas
//grava os resultados no arquivo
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

void server(int readfd, int writefd){
    char buff[MAXBUFF] = {0};
    char nome_saida[MAXBUFF + 16];
    int n, fd;
    FILE *arq, *saida;
    float *notas = NULL, valor;
    int tamanho = 0, capacidade = 16;

    //recebe o nome do arquivo pelo pipe1
    if((n = read(readfd, buff, MAXBUFF - 1)) <= 0){
        fprintf(stderr, "\nFuncao server: erro no recebimento do nome do arquivo!\n");
        exit(1);
    }
    buff[n] = '\0';

    //abre o arquivo somente para leitura 
    if((fd = open(buff, O_RDONLY)) < 0){
        snprintf(buff, MAXBUFF, "\nErro: servidor nao consegue abrir o arquivo solicitado!\n");
        envia_msg(writefd, buff);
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

    //calcula as estimativas e monta a resposta
    snprintf(buff, MAXBUFF,
        "\n===== Estimativas estatisticas (%d valores) =====\n"
        "Media simples ........... %.2f\n"
        "Media aparada (%d%%) ..... %.2f\n"
        "Mediana ................. %.2f\n"
        "Moda .................... %.2f\n"
        "Amplitude ............... %.2f\n"
        "Desvio padrao ........... %.2f\n",
        tamanho,
        media_simples(tamanho, notas),
        PERCENTUAL_APARADA, media_aparada(tamanho, PERCENTUAL_APARADA, notas),
        mediana(tamanho, notas),
        moda(tamanho, notas),
        amplitude(tamanho, notas),
        desvio_padrao(tamanho, notas));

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

float media_simples(int tamanho, float notas[]){
    float soma = 0;
    int i;
    for(i = 0; i < tamanho; i++)
        soma += notas[i];
    return soma / tamanho;
}

//descarta percentual dos menores e dos maiores valores e tira a média
float media_aparada(int tamanho, int percentual, float notas[]){
    int k = (tamanho * percentual) / 100;   //qtos cortar em cada ponta p calcular a media aparada
    float *ord, soma = 0;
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

//valor mais frquqente, se tiver empate retorna o menor valor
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
    float min = notas[0], max = notas[0];
    int i;
    for(i = 1; i < tamanho; i++){
        if(notas[i] < min) min = notas[i];
        if(notas[i] > max) max = notas[i];
    }
    return max - min;
}

// desvio padrao amostral (n-1)
float desvio_padrao(int tamanho, float notas[]){
    float media, soma = 0;
    int i;
    if(tamanho < 2)
        return 0;
    media = media_simples(tamanho, notas);
    for(i = 0; i < tamanho; i++)
        soma += (notas[i] - media) * (notas[i] - media);
    return sqrt(soma / (tamanho - 1));
}