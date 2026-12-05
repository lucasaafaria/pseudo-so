# Pseudo-SO

Trabalho prático de Fundamentos de Sistemas Operacionais (UnB): um pseudo-SO multiprogramado com
gerenciadores de processos, memória, E/S e arquivos. A especificação está em
[Implementacao_FSO.pdf](Implementacao_FSO.pdf).

## Requisitos

- Linux (ou outro ambiente UNIX)
- `g++` 11 ou superior (padrão C++20)
- GNU Make

Nenhuma biblioteca de terceiros é utilizada.

## Compilar

```bash
make
```

## Executar

```bash
./dispatcher processes.txt files.txt string.txt
```

Exemplo da especificação:

```bash
./dispatcher examples/spec/processes.txt examples/spec/files.txt examples/spec/string.txt
```

Exemplo com preempção, disputa de dispositivo e processo rejeitado:

```bash
./dispatcher examples/mixed/processes.txt examples/mixed/files.txt examples/mixed/string.txt
```

## Testar

```bash
make test
```

## Organização

| Caminho | Conteúdo |
|---|---|
| `src/` | Código-fonte do pseudo-SO |
| `examples/` | Arquivos de entrada de exemplo |
| `tests/` | Testes unitários e o mini framework de testes (`test_framework.hpp`) |
| `docs/decisoes.md` | Registro das decisões de projeto e das alternativas consideradas |
