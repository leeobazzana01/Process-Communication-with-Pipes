#include <stdio.h> //importa o printf, scanf, perror, fprintf PARA ENTRADA E SAÍDA FORMATADAS
#include <stdlib.h> //importa exit e é usada p encerrar o processo
#include <string.h>  //importa strlen p medir o tamanho do nome do arquivo
#include <unistd.h> //importa pipe, fork, read, write e close
#include <fcntl.h> //importa open a as flags 'O_RDONLY'

#define MAXBUFF 1024 //define o tamanho total dos buffers, o total de caracteres que 'read' e 'write' tem como limite 
#define MAXBUFF_SZ "1023" //usado com scanf para realizar a leitura dos caracteres, concatenando com o \0

//prototipagem das funções recebendo dois inteiros (descritores de pipe) e nao retornando nada.
void client(int, int); 
void server(int, int);

//prototipagem das funções de cálculo das estimativas
float media_simples(int tamanho, float notas[]);
float media_aparada(int tamanho, float notas[]);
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

void server(int readfd, int writefd){
    char buff[MAXBUFF] = {0};
    int n, fd;

    if ((n = read(readfd, buff, MAXBUFF)) <= 0){
        printf("\nFunção server: erro no recebimento do nome do arquivo!\n");
        exit(0);
    }
    buff[n] = '\0'; //removendo o lixo do final da variavel

    if ((fd = open(buff, 0)) < 0){
        printf(buff, "\nErro: servidor nao consegue abrir o arquivo solicitado!\n");        
    }

    n = strlen(buff);
    if(write(writefd, buff, n) !=n){
        printf("Funcao Server: erro no envio da mensagem de erro!\n");
        exit(0);
    }
    else{
        //se abriuu o arquivo, entao le os dados e envia para o client
        while((n = read(fd, buff, MAXBUFF)) > 0){
            if (write(writefd, buff, n) != n){
                printf("\n\nFuncao server: erro no envio do conteudo do arquivo!\n");
                exit(0);
            }

            if(n < 0){
                printf("\nFuncao server: erro na leitura do conteudo do arquivo!");
                exit(0);
            }
        }
    }
    return;
}

