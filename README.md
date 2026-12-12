# Comunicação de Processos com Pipes

## Como compilar e rodar em Distribuições Linux (debian)

Requisitos: 
-Compilador gcc (se não for nativo da sua distribuição)
-Git e Github previamente configurados

Passo a passo:

0. Clonar o repositório
```git
git clone https://github.com/leeobazzana01/Process-Communication-with-Pipes/tree/main
```
1. Compilar o código (substitua 'arquivo_compilado' pelo nome de sua escolha)
```C
gcc -o arquivo_compilado pipes_linux.c -lm -pthread
```
2. Executar
```
./arquivo_compilado
```

## Como compilar e rodar no Windows

Requisitos: 
-Compilador gcc (MinGW) instalado e configurado no PATH
-Git e Github previamente configurados

Passo a passo:

0. Clonar o repositório
```git
git clone https://github.com/leeobazzana01/Process-Communication-with-Pipes
```
1. Compilar o código (substitua 'arquivo_compilado' pelo nome de sua escolha)
```C
gcc -o arquivo_compilado pipes_windows.c -lm
```
2. Executar (no PowerShell; no Prompt de Comando use apenas `arquivo_compilado`)
```
.\arquivo_compilado
```
