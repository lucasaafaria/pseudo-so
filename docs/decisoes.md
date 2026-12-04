# Registro de decisões

Este arquivo registra cada decisão de projeto, as alternativas consideradas e o motivo da escolha.
Ele serve de base para o relatório final.

Cada entrada segue o formato: **contexto**, **opções consideradas**, **decisão** e **motivo**.
Decisões ainda em aberto ficam na seção [Decisões pendentes](#decisões-pendentes).

---

## D01 — Linguagem de programação

- **Data:** 03/12/2026
- **Contexto:** a especificação permite qualquer linguagem, desde que use apenas a biblioteca
  padrão, compile em ambiente UNIX e tenha o padrão declarado. A seção 3 exige uma solução de
  sincronização (semáforos, monitores ou troca de mensagens) e o exemplo de execução é
  `./dispatcher processes.txt files.txt string.txt`. Todos os integrantes precisam explicar o código.
- **Opções consideradas:**

  | Linguagem | Pontos fortes | Pontos fracos |
  |---|---|---|
  | C++ | Gera o binário `./dispatcher`; classes mapeiam para os módulos pedidos; STL fornece filas, listas e mapas; threads e semáforos na biblioteca padrão | Mais verbosa que Python; exige cuidado com memória |
  | Python 3 | Mais rápida de escrever e de ler; `threading` tem semáforos e condições | Não gera binário; tipagem dinâmica esconde erros até a execução |
  | Java | Monitores nativos da linguagem (`synchronized`); citada na própria especificação | Verbosa; pouca familiaridade do grupo; execução via `java Dispatcher` |
  | C99 | Escolha clássica da disciplina; pthreads e semáforos POSIX | Filas, parsing e memória feitos à mão: caminho mais lento e sujeito a erros |
  | Rust | Binário nativo; threads, `Mutex` e canais na biblioteca padrão | Curva de aprendizado incompatível com o prazo; toolchain pode não existir na máquina da professora |
  | JavaScript (Node) | Linguagem de maior domínio | Sem semáforos nem monitores na biblioteca padrão; depende da versão do Node instalada |

- **Decisão:** C++.
- **Motivo:** é a única opção que reúne binário nativo com o nome esperado, compilador presente em
  qualquer Linux, primitivas reais de sincronização e contêineres prontos para o escalonador e o LRU.

## D02 — Padrão da linguagem

- **Data:** 03/12/2026
- **Contexto:** a especificação exige que o padrão seja declarado e que o código recompile na
  máquina da professora. O compilador disponível no desenvolvimento é o g++ 11.4.
- **Opções consideradas:**
  - **C++17:** compila a partir do GCC 8, mas não tem semáforos na biblioteca padrão; seria preciso
    construí-los com `mutex` e `condition_variable`.
  - **C++20:** traz `std::counting_semaphore`, `std::binary_semaphore` e `std::jthread`. Exige
    GCC 11 ou superior (Ubuntu 22.04 em diante).
  - **C++23 / C++26:** testados no g++ 11.4. A opção `-std=c++26` é rejeitada, e os cabeçalhos úteis
    do C++23 (`<expected>`, `<print>`) não existem. Nenhum recurso desses padrões é necessário.
- **Decisão:** C++20, compilado com `g++ -std=c++20 -Wall -Wextra -Wpedantic -pthread`.
- **Motivo:** os semáforos da biblioteca padrão correspondem diretamente ao conteúdo da seção 3 da
  especificação. O custo é exigir GCC 11+, o que será informado no read-me.
- **Observação:** `<format>` não existe no GCC 11, então a saída usa `iostream`.

## D03 — Tempo lógico em vez de tempo real

- **Data:** 03/12/2026
- **Contexto:** o quantum é de 1 ms e os tempos de chegada e de CPU vêm do arquivo de entrada.
- **Opções consideradas:**
  - **Relógio real** (`sleep` de 1 ms por quantum): a saída depende do escalonador do SO hospedeiro
    e pode variar entre execuções.
  - **Relógio lógico:** um contador inteiro em que 1 tique = 1 quantum = 1 instrução.
- **Decisão:** relógio lógico.
- **Motivo:** torna a execução determinística, de modo que a mesma entrada sempre gera a mesma
  saída e os testes podem comparar resultados exatos.

## D04 — Arquitetura: núcleo puro primeiro, concorrência por último

- **Data:** 03/12/2026
- **Contexto:** o trabalho deve ser dividido em pelo menos cinco módulos (processos, filas,
  memória, recursos e arquivos), e o grupo quer testar cada parte isoladamente.
- **Opções consideradas:**
  - **Threads desde o início:** cada processo simulado é uma thread desde a primeira versão.
    Erros de lógica e de sincronização ficam misturados e difíceis de isolar.
  - **Núcleo puro + camada de concorrência:** os módulos são classes sem threads e sem impressão
    na tela; a sincronização entra depois, sobre uma simulação que já funciona.
- **Decisão:** núcleo puro primeiro. O plano tem dez unidades:

  | # | Unidade | Responsabilidade |
  |---|---|---|
  | 0 | Esqueleto | Makefile, estrutura de pastas, framework de testes, repositório |
  | 1 | Leitura da entrada | Converte os três arquivos `.txt` em estruturas simples |
  | 2 | Processos | Registro do processo: PID, prioridade, tempo restante, estado |
  | 3 | Memória | Paginação com LRU local; 8 frames de tempo real e 12 de usuário |
  | 4 | Recursos | Alocação e liberação dos dispositivos de E/S |
  | 5 | Arquivos | Alocação contígua com first-fit, criação, remoção e mapa do disco |
  | 6 | Filas | Fila FIFO de tempo real e três filas com realimentação |
  | 7 | Despachante | Laço do relógio: chegada, admissão, despacho, preempção, saída |
  | 8 | Concorrência | Processos como threads, CPU entregue por semáforos |
  | 9 | Entrega | Read-me, relatório e pacote final |

- **Motivo:** as unidades 1 a 6 não dependem umas das outras, podem ser desenvolvidas em paralelo
  pelos integrantes e cada uma tem testes próprios.

## D05 — Testes sem bibliotecas de terceiros

- **Data:** 03/12/2026
- **Contexto:** a especificação proíbe bibliotecas de terceiros, o que exclui GoogleTest e Catch2.
- **Opções consideradas:**
  - **Sem testes automatizados:** validar apenas executando o programa manualmente.
  - **`assert` puro:** interrompe no primeiro erro e não informa os valores comparados.
  - **Mini framework próprio:** um cabeçalho com as macros `TEST`, `CHECK` e `CHECK_EQ`.
- **Decisão:** mini framework próprio em `tests/test_framework.hpp`, executado com `make test`.
  Cada arquivo `tests/*_test.cpp` vira um executável de teste.
- **Motivo:** permite testar cada módulo isoladamente, mostra todos os erros de uma execução e
  não adiciona nenhuma dependência.

## D06 — Leitura dos arquivos de entrada

- **Data:** 03/12/2026
- **Contexto:** os três arquivos `.txt` precisam virar estruturas de dados. A especificação não
  diz o que fazer com linhas malformadas, e os arquivos de teste da professora podem ter sido
  criados em outro sistema (fim de linha `\r\n`, espaços ou linhas em branco sobrando).
- **Opções consideradas:**
  - **Entrada das funções:** receber o caminho do arquivo ou receber um `std::istream`.
  - **Linha malformada:** ignorar a linha e continuar; devolver um valor opcional (`std::optional`);
    ou lançar uma exceção com o número da linha.
  - **Espaços e linhas em branco:** exigir o formato exato ou tolerar variações.
  - **Nome de arquivo:** `char` (a especificação fala em "uma letra") ou `std::string`.
- **Decisão:**
  - As funções recebem `std::istream`; só o `main` abre arquivos.
  - Linha malformada lança `ParseError` com o número da linha; o programa encerra com mensagem.
  - Espaços ao redor dos campos, `\r` no fim da linha e linhas em branco são ignorados.
  - Nome de arquivo é `std::string`.
  - O parser valida apenas a **forma** (quantidade de campos, campos numéricos, código de
    operação). Regras de significado, como prioridade entre 0 e 3 ou processo inexistente, ficam
    nos módulos que usam os dados.
- **Motivo:** com `istream` os testes usam texto em memória, sem arquivos auxiliares. Ignorar uma
  linha silenciosamente mudaria a numeração dos PIDs e produziria uma saída errada sem aviso; a
  exceção torna o erro visível. A tolerância a espaços evita falhas por diferenças triviais entre
  máquinas.

## D07 — Uso do prefixo `std::`

- **Data:** 03/12/2026
- **Contexto:** repetir `std::` em todo lugar deixa o código carregado.
- **Opções consideradas:**
  - **`std::` sempre explícito:** sem risco de conflito, porém verboso.
  - **`using namespace std`:** elimina o prefixo, mas traz todos os nomes da biblioteca padrão
    (`queue`, `list`, `count`, `find`, `move`...), que podem colidir com nomes do próprio projeto.
    Em cabeçalhos, afetaria todos os arquivos que os incluem.
  - **Declarações `using` específicas:** importar apenas os nomes mais usados, como
    `using std::string;` e `using std::vector;`.
- **Decisão:** declarações `using` específicas nos arquivos `.cpp`. Cabeçalhos (`.hpp`) sempre
  escrevem `std::` por extenso.
- **Motivo:** remove a maior parte da repetição sem risco de colisão de nomes e mantém claro o
  que pertence à biblioteca padrão.

---

## Observações sobre a especificação

### O01 — Significado da pré-carga de uma página

Aplicando LRU puro às strings de referência do exemplo, obtêm-se 8 e 16 faltas de página. A
especificação informa 7 e 15. Os valores só coincidem se a **primeira página referenciada for
carregada sem contar falta**. Essa é a interpretação adotada para "a pré-carga é definida em uma
página".

### O02 — Inconsistência na operação 5 do exemplo

A linha de entrada é `1, 0, E, 2` (código 0, criar o arquivo E com 2 blocos), mas a saída esperada
diz que o processo 1 não pôde **deletar** o arquivo E. Seguindo a entrada, E seria criado nos
blocos 8 e 9. A tratar na decisão sobre o módulo de arquivos (unidade 5).

---

## Decisões pendentes

| # | Questão | Unidade |
|---|---|---|
| P1 | Quando as operações de arquivo são executadas: todas ao final, na ordem do arquivo, ou vinculadas às instruções de cada processo | 5 / 7 |
| P2 | Significado dos campos de dispositivo: quantidade solicitada ou número do dispositivo | 4 |
| P3 | Momento de alocação de memória e dispositivos: tudo na admissão ou sob demanda | 7 |
| P4 | Política de realimentação: velocidade do rebaixamento e limiar do envelhecimento (aging) | 6 |
| P5 | Formato da saída quando um processo de usuário é preemptado | 7 |
| P6 | Requisições impossíveis (por exemplo, processo de tempo real pedindo 9 frames ou uma impressora): rejeitar ou ignorar | 3 / 4 |
| P7 | Usar threads reais com semáforos ou manter a simulação sequencial | 8 |
| P8 | Como tratar a inconsistência O02 | 5 |

---

## Uso de IA

A especificação (seção 6) exige que o relatório indique o uso de IA e a ferramenta utilizada.

- **Ferramenta:** Claude Code (Anthropic).
- **Uso até o momento:** avaliação das linguagens, elaboração do plano em unidades e criação do
  esqueleto do projeto (unidade 0).
