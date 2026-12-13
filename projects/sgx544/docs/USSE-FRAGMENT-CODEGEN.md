# Fragmento bruto gerado no caminho do shader fragment

Esta nota descreve uma rotina do driver GLES P5200 que acrescenta palavras a
um buffer de código ao preparar um shader fragment. Ela registra a saída
observada; não decodifica essas palavras como instruções USSE e não prova que
foram aceitas ou executadas pela GPU.

## Caminho e origem

Fonte: `libGLESv2_POWERVR_SGX544_115.so.1.12.2701748`, ELF32 i386, SHA-256
`2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c`.

Na análise headless somente leitura, `FUN_00066570` (`SetupUSEFragmentShader`)
chama `FUN_00064d80` nos endereços Ghidra `0x66f30`, `0x66fe4`, `0x6751d`,
`0x67573`, `0x67e85` e `0x67ee5`. Os argumentos variam entre esses caminhos;
os valores recorrentes incluem `param_2=1`, `param_3=4` ou `5`, `param_4=0`,
`param_5=0` ou `1`, `param_6=0` ou `1`, e `param_7=0`. Os valores e ponteiros
não recebem nomes de formato ou de recurso nesta implementação.

`FUN_00064d80` (Ghidra `0x64d80`, ELF VA `0x54d80`) escreve um prefixo de
20 dwords e chama `FUN_00072310` (Ghidra `0x72310`, ELF VA `0x62310`) para
escrever o final variável. A rotina original devolve um comprimento em bytes;
`sgx544_usse_fragment_codegen_emit()` devolve a quantidade de dwords.

## Prefixo de 20 dwords

Chamando `i = sequence_index` e `v = raw_input_word`, a transcrição dos campos
observados é:

| Palavra | Expressão observada |
|---:|---|
| 0 | `(i << 21) | 0x00000004` |
| 1 | `0xfca00000` |
| 2 | `((i + 1) << 21) | 0x60003680` |
| 3 | `0x50a30008` |
| 4 | `((i + 2) << 21) | 0x60002880` |
| 5 | `0x50a30008` |
| 6 | `(i + 2) | (i << 21) | (i << 14) | ((i + 1) << 7)` |
| 7 | `0xa8800400` |
| 8 | `((i + 1) << 21) | 0x60002900` |
| 9 | `0x50a30008` |
| 10 | `(i + 1) | (i << 21) | (i << 14) | 0x80000600` |
| 11 | `0xa8820400` |
| 12 | `(v & 0x001fffff) | ((i + 2) << 21)` |
| 13 | `((v >> 17) & 0x1f0) | ((v >> 26) << 12) | 0xfca00000` |
| 14 | `((i + 1) << 21) | 0x00000400` |
| 15 | `0xfca00000` |
| 16 | Palavra 6 |
| 17 | `0xa8800480` |
| 18 | `((i + 1) << 21) | 0x00000008` |
| 19 | `0xfca00040` |

Os asserts do produtor limitam `i + 1` e `i + 2` a `0x7f`. Portanto, o codec
aceita `sequence_index` até 125, sem restrição de paridade. Quando
`raw_layout_flag` é diferente de zero, o helper verifica o bit baixo de
`raw_insert_word` e chama o assert de `hwdefs/usecodegen.h:0x566` se ele estiver
marcado. O host API reproduz essa rejeição antes de escrever no buffer.

## Final variável

`raw_table_selector` admite os valores observados 0, 1 e 2. No código i386,
eles selecionam índices 0, 1 e 3 em três tabelas de dwords. O `objdump` mostra
as tabelas nos ELF VAs `0xa5a40`, `0xa5a80` e `0xa5ac0`; os valores usados por
estes três seletores são:

| Seletor bruto | Tabela A | Tabela B | Tabela C |
|---:|---:|---:|---:|
| 0 | `0` | `0` | `0` |
| 1 | `2` | `0` | `0x80` |
| 2 | `1` | `0` | `0` |

O ramo final depende dos argumentos brutos `raw_layout_flag`,
`raw_pair_variant` e `raw_terminator_flag`:

- `raw_layout_flag == 0` faz o helper receber o seletor 4; qualquer valor
  diferente de zero faz receber 8.
- Com `raw_pair_variant == 0` e layout 4, o final é um par de palavras que
  contém `raw_insert_word`, o índice e a tabela A/B.
- Com layout 8 e `raw_pair_variant == 0`, são emitidas seis palavras: os
  valores fixos `0x01000001`, `0xfa100000`, `0x01010101`, `0xfa100000` e o
  par que contém o índice e as tabelas A/B.
- Com `raw_pair_variant != 0`, o ramo alternativo emite duas palavras usando
  `0xe8a00802` e a tabela C. O seletor de layout entra no campo baixo desse
  par como `0` ou `3 << 4`.
- Com `raw_terminator_flag != 0`, são anexadas duas palavras: `0` e
  `0xf8200000` para o primeiro ramo, ou `0` e `0xf9200000` para o alternativo.

O codec implementa essa lógica em
`src/usse_fragment_codegen.c`. `tests/host/test_usse_fragment_codegen.c`
confere vetores literais para os três seletores, ambos os ramos, o final de
seis palavras, os terminadores, limites e erros sem escrita parcial.

## Um detalhe do decompilador

No pseudocódigo de `FUN_00072310`, o valor que escolhe entre layout 4 e 8
parece vir de uma chamada a `FUN_0001b66e`. A listagem i386 esclarece a
sequência: o chamador carrega o terceiro argumento em EAX e chama o thunk PIC
no ELF VA `0xb66e`; o thunk executa `mov (%esp), %ebx; ret`, sem alterar EAX.
Assim, os testes em EAX usam o argumento recebido, não um retorno de uma
função de revisão de hardware.

## Limites

A proveniência é somente estática: decompilação Ghidra em modo somente leitura
e comparação independente com `i686-linux-gnu-objdump`, incluindo as
constantes e tabelas. Os testes são vetores de host sintéticos. Nenhum shader
foi submetido à GPU. O significado ISA das palavras, seus bancos, endereço de
execução, associação com uma operação de textura específica e aceitação por
revisões distintas da SGX544 permanecem desconhecidos.
